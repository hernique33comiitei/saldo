// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.saldo.ui as UI
import org.saldo.core

RefreshablePage {
    id: page

    // Optional: only this account's transactions.
    property string accountId: ""
    // One bill of the card in accountId (TransactionsModel.bill): the month
    // filter is hidden then, a bill has its own dates.
    property string bill: ""
    // Optional, when opened from the overview: the month ("yyyy-MM"), the kind
    // (TransactionsModel.Kind) and the category (TransactionsModel.category).
    property string month: ""
    property int kind: TransactionsModel.All
    property string category: ""
    // Open beside the overview (Main.openStatement): a Close action.
    property bool beside: false
    // In its own column beside the overview, which has Refresh and the eye.
    readonly property bool sideColumn: beside && applicationWindow().pageStack.columnView.columnResizeMode === Kirigami.ColumnView.DynamicColumns
    // Phones: filters as chips, totals as tiles, rows with round icons.
    readonly property bool phone: Kirigami.Settings.isMobile

    title: i18n("Transactions")
    // Beside the overview (Main.openStatement), a column of its own width.
    Kirigami.ColumnView.fillWidth: false

    actions: [
        Kirigami.Action {
            text: i18n("Refresh")
            icon.name: "view-refresh"
            // No shortcuts on phones: a menu showed them over the text ("Ctrl+H").
            shortcut: Kirigami.Settings.isMobile ? "" : StandardKey.Refresh
            displayHint: page.phone ? Kirigami.DisplayHint.IconOnly : Kirigami.DisplayHint.NoPreference
            visible: !page.sideColumn
            enabled: Credentials.configured && !SyncManager.running
            onTriggered: SyncManager.sync()
        },
        PrivacyAction {
            visible: !page.sideColumn
        },
        Kirigami.Action {
            // In its own column only; covering the overview, Back does it.
            visible: page.sideColumn
            text: i18nc("@action:button close the statement opened beside the overview", "Close")
            icon.name: "window-close-symbolic"
            onTriggered: applicationWindow().pageStack.pop()
        }
    ]

    header: QQC2.Control {
        padding: Kirigami.Units.largeSpacing
        // Desktop: the filters and totals start where the list's section
        // titles ("Today") do, the style's padding of a section header (at
        // largeSpacing they stood left of the titles in Plasma's Breeze).
        leftPadding: sectionMetrics.leftPadding
        rightPadding: sectionMetrics.rightPadding
        // Phones: the page's side margins.
        Component.onCompleted: {
            if (page.phone) {
                leftPadding = Kirigami.Units.gridUnit;
                rightPadding = Kirigami.Units.gridUnit;
            }
        }
        contentItem: ColumnLayout {
            spacing: page.phone ? Kirigami.Units.largeSpacing : Kirigami.Units.smallSpacing

            // Only measured (hidden: no room in the layout).
            UI.SectionHeader {
                id: sectionMetrics
                section: ""
                visible: false
            }

            Flow {
                id: filters

                // Side by side when they all fit in one row; otherwise each
                // one the whole width (wrapped at their own widths, beside the
                // overview they stood ragged, one under the other). From the
                // filters' own sizes, which never depend on the widths set here.
                readonly property real searchWidth: Kirigami.Units.gridUnit * 16
                readonly property bool stacked: {
                    let row = searchWidth;
                    for (const box of [monthBox, categoryBox, kindBox]) {
                        if (box.visible) {
                            row += spacing + box.implicitWidth;
                        }
                    }
                    return width < row;
                }

                Layout.fillWidth: true
                spacing: Kirigami.Units.smallSpacing

                UI.SearchField {
                    id: search
                    width: page.phone || filters.stacked ? parent.width : filters.searchWidth
                    delaySearch: true
                    onAccepted: transactions.searchText = text
                }
                UI.Select {
                    id: monthBox
                    width: filters.stacked ? parent.width : implicitWidth
                    visible: !page.phone && page.bill.length === 0
                    model: [{ text: i18n("All months"), value: "" }].concat(FinanceSummary.months)
                    textRole: "text"
                    valueRole: "value"
                    onActivated: transactions.month = currentValue
                    // The list is rebuilt (newest first) whenever the summary
                    // reloads; stay on the month the list is filtered by.
                    onModelChanged: Qt.callLater(() => currentIndex = Math.max(0, indexOfValue(transactions.month)))
                    // Opened on a month (the overview's).
                    Component.onCompleted: currentIndex = Math.max(0, indexOfValue(transactions.month))
                }
                UI.Select {
                    id: categoryBox
                    width: filters.stacked ? parent.width : implicitWidth
                    visible: !page.phone
                    model: [{ text: i18n("All categories"), value: "" }].concat(transactions.categories)
                    textRole: "text"
                    valueRole: "value"
                    onActivated: transactions.category = currentValue
                    // Rebuilt on every reload: stay on the category picked.
                    onModelChanged: Qt.callLater(() => currentIndex = Math.max(0, indexOfValue(transactions.category)))
                }
                UI.Select {
                    id: kindBox
                    width: filters.stacked ? parent.width : implicitWidth
                    visible: !page.phone
                    model: [
                        { text: i18n("Income and expenses"), value: TransactionsModel.All },
                        { text: i18n("Income only"), value: TransactionsModel.Income },
                        { text: i18n("Expenses only"), value: TransactionsModel.Expense }
                    ]
                    textRole: "text"
                    valueRole: "value"
                    onActivated: transactions.kind = currentValue
                    Component.onCompleted: currentIndex = Math.max(0, indexOfValue(transactions.kind))
                }
            }

            // Phones: the month (a menu) and the kind as chips, scrolling
            // sideways when they do not fit.
            Flickable {
                Layout.fillWidth: true
                visible: page.phone
                implicitHeight: chips.implicitHeight
                contentWidth: chips.implicitWidth
                flickableDirection: Flickable.HorizontalFlick
                boundsBehavior: Flickable.StopAtBounds
                clip: true

                Row {
                    id: chips
                    spacing: Kirigami.Units.smallSpacing

                    UI.Chip {
                        id: monthChip
                        visible: page.bill.length === 0
                        dropDown: true
                        checked: transactions.month.length > 0
                        text: {
                            const month = transactions.month;
                            const entry = FinanceSummary.months.find(candidate => candidate.value === month);
                            return month.length > 0 && entry ? entry.text : i18n("All months");
                        }
                        onClicked: monthMenu.popup(monthChip, 0, monthChip.height)
                    }
                    // The category: a menu while none is picked, then its name
                    // with a ✕ that goes back to all of them.
                    UI.Chip {
                        id: categoryChip
                        readonly property bool on: transactions.category.length > 0
                        dropDown: !on
                        removable: on
                        checked: on
                        text: {
                            if (!on) {
                                return i18nc("@action:button filter chip that picks a category", "Category");
                            }
                            const entry = transactions.categories.find(candidate => candidate.value === transactions.category);
                            return entry ? entry.text : transactions.category;
                        }
                        onClicked: categoryMenu.popup(categoryChip, 0, categoryChip.height)
                        onRemoved: transactions.category = ""
                    }
                    Repeater {
                        model: [
                            { text: i18nc("@option:check transaction filter chip: income and expenses", "All"), value: TransactionsModel.All },
                            { text: i18n("Income"), value: TransactionsModel.Income },
                            { text: i18n("Expenses"), value: TransactionsModel.Expense }
                        ]
                        delegate: UI.Chip {
                            required property var modelData
                            text: modelData.text
                            checked: transactions.kind === modelData.value
                            onClicked: transactions.kind = modelData.value
                        }
                    }
                }
            }

            // Phones: the totals of what the list shows, as two tiles.
            RowLayout {
                Layout.fillWidth: true
                visible: page.phone && list.count > 0
                spacing: Kirigami.Units.largeSpacing

                Repeater {
                    // Colors by name, looked up in the delegate: a model holding the
                    // colors themselves is rebuilt when they change, while Kirigami
                    // is still handing them out, and the app crashed.
                    model: [
                        { name: i18n("Income"), value: transactions.totalIncome, colorRole: "positiveTextColor", icon: "go-down-symbolic" },
                        { name: i18n("Expenses"), value: Math.abs(transactions.totalExpense), colorRole: "negativeTextColor", icon: "go-up-symbolic" }
                    ]
                    delegate: Rectangle {
                        id: total
                        required property var modelData
                        readonly property color tone: Kirigami.Theme[modelData.colorRole]

                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        implicitHeight: totalRow.implicitHeight + Kirigami.Units.largeSpacing * 2
                        radius: UI.Tokens.radiusInner
                        color: UI.Tokens.tint(Kirigami.Theme.backgroundColor, total.tone, UI.Tokens.tintChip)

                        RowLayout {
                            id: totalRow
                            anchors {
                                fill: parent
                                margins: Kirigami.Units.largeSpacing
                            }
                            spacing: Kirigami.Units.smallSpacing

                            Kirigami.Icon {
                                source: total.modelData.icon
                                implicitWidth: Kirigami.Units.iconSizes.small
                                implicitHeight: Kirigami.Units.iconSizes.small
                                isMask: true
                                color: total.tone
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 0
                                QQC2.Label {
                                    Layout.fillWidth: true
                                    text: total.modelData.name
                                    elide: Text.ElideRight
                                    font: Kirigami.Theme.smallFont
                                }
                                MoneyLabel {
                                    Layout.fillWidth: true
                                    value: total.modelData.value
                                    color: total.tone
                                    font.weight: Font.Bold
                                    fontSizeMode: Text.HorizontalFit
                                    minimumPointSize: Kirigami.Theme.defaultFont.pointSize * 0.7
                                }
                            }
                        }
                    }
                }
            }

            // Phones: how many rows the filters match, and what they add up to.
            QQC2.Label {
                Layout.fillWidth: true
                visible: page.phone && list.count > 0
                font: Kirigami.Theme.smallFont
                opacity: 0.7
                elide: Text.ElideRight
                text: i18np("%1 transaction · net %2", "%1 transactions · net %2", transactions.totalCount,
                            Config.privacyMode ? Money.masked : Money.formatSigned(transactions.net))
            }

            // The filters' totals, each in a tag: side by side, more rows when
            // narrow (as a line of small text they read as a loose string, and
            // beside the overview it broke anywhere). Fixed items: theme colors
            // never go into a model.
            Flow {
                Layout.fillWidth: true
                Layout.topMargin: Kirigami.Units.smallSpacing
                visible: !page.phone && list.count > 0
                spacing: Kirigami.Units.smallSpacing

                UI.StatTag {
                    label: i18nc("@label number of transactions the filters match, before the number", "Transactions")
                    value: Money.number(transactions.totalCount)
                }
                UI.StatTag {
                    label: i18nc("@label income of the filtered transactions, before its amount", "Income")
                    value: Config.privacyMode ? Money.masked : Money.format(transactions.totalIncome)
                    tint: Kirigami.Theme.positiveTextColor
                }
                UI.StatTag {
                    label: i18nc("@label expenses of the filtered transactions, before its amount", "Expenses")
                    value: Config.privacyMode ? Money.masked : Money.format(transactions.totalExpense)
                    tint: Kirigami.Theme.negativeTextColor
                }
                // Colored by its sign, except hidden: the color would tell it.
                UI.StatTag {
                    label: i18nc("@label income minus expenses of the filtered transactions, before its amount", "Net")
                    value: Config.privacyMode ? Money.masked : Money.formatSigned(transactions.net)
                    tint: Config.privacyMode || Math.abs(transactions.net) < 0.005 ? Kirigami.Theme.textColor
                          : transactions.net < 0 ? Kirigami.Theme.negativeTextColor : Kirigami.Theme.positiveTextColor
                }
            }
        }
        background: Rectangle {
            // Phones: flat, in the page's color.
            color: page.phone ? Kirigami.Theme.backgroundColor : Kirigami.Theme.alternateBackgroundColor
            Kirigami.Separator {
                visible: !page.phone
                anchors {
                    left: parent.left
                    right: parent.right
                    bottom: parent.bottom
                }
            }
        }
    }

    TransactionDialog {
        id: transactionDialog
    }

    // Phones: the months of the month chip.
    UI.Menu {
        id: monthMenu

        Instantiator {
            model: [{ text: i18n("All months"), value: "" }].concat(FinanceSummary.months)
            delegate: QQC2.MenuItem {
                required property var modelData
                text: modelData.text
                onTriggered: transactions.month = modelData.value
            }
            onObjectAdded: (index, object) => monthMenu.insertItem(index, object)
            onObjectRemoved: (index, object) => monthMenu.removeItem(object)
        }
    }

    // Phones: the categories of the category chip.
    UI.Menu {
        id: categoryMenu

        Instantiator {
            model: [{ text: i18n("All categories"), value: "" }].concat(transactions.categories)
            delegate: QQC2.MenuItem {
                required property var modelData
                text: modelData.text
                onTriggered: transactions.category = modelData.value
            }
            onObjectAdded: (index, object) => categoryMenu.insertItem(index, object)
            onObjectRemoved: (index, object) => categoryMenu.removeItem(object)
        }
    }

    // A purchase's installment, after its description.
    Component {
        id: installmentBadgeComponent
        UI.Badge {}
    }

    Component {
        id: desktopRow
        UI.ListRow {
            id: delegate
            required property var model
            required property int index

            width: ListView.view.width
            onClicked: transactionDialog.openFor(transactions, transactions.get(index))
            contentItem: TransactionContent {
                description: delegate.model.description
                categoryLabel: delegate.model.categoryLabel
                categoryIcon: delegate.model.categoryIcon
                accountName: delegate.model.accountName
                installment: delegate.model.installment
                amount: delegate.model.amount
                currency: delegate.model.currency
                pending: delegate.model.pending
                internal: delegate.model.internal
                showAccount: page.accountId.length === 0
                installmentBadge: installmentBadgeComponent
            }
        }
    }

    // Phones: round category icon (green for money in, grey between the
    // user's own accounts), bold description, the amount with its state below.
    Component {
        id: phoneRow
        UI.ListRow {
            id: row
            required property var model
            required property int index

            width: ListView.view.width
            onClicked: transactionDialog.openFor(transactions, transactions.get(index))

            contentItem: RowLayout {
                spacing: Kirigami.Units.largeSpacing
                opacity: row.model.pending ? 0.75 : 1

                UI.IconBadge {
                    source: row.model.internal ? "exchange-positions" : row.model.categoryIcon
                    tint: row.model.internal ? Kirigami.Theme.disabledTextColor
                        : row.model.amount > 0.005 ? Kirigami.Theme.positiveTextColor
                        : Kirigami.Theme.highlightColor
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0
                    // The installment badge follows the description's text
                    // (the description's sizes: see TransactionContent).
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Kirigami.Units.smallSpacing
                        QQC2.Label {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 0
                            Layout.maximumWidth: Math.ceil(implicitWidth)
                            Layout.horizontalStretchFactor: 1000
                            text: row.model.description
                            font.weight: Font.DemiBold
                            elide: Text.ElideRight
                            maximumLineCount: 1
                        }
                        UI.Badge {
                            visible: row.model.installment.length > 0
                            text: row.model.installment
                            accessibleName: i18n("installment %1", row.model.installment)
                        }
                        Item {
                            Layout.fillWidth: true
                            Layout.horizontalStretchFactor: 1
                        }
                    }
                    QQC2.Label {
                        Layout.fillWidth: true
                        text: [
                            row.model.internal ? i18n("Between your accounts") : row.model.categoryLabel,
                            page.accountId.length === 0 ? row.model.accountName : ""
                        ].filter(part => part && part.length > 0).join(" · ")
                        elide: Text.ElideRight
                        maximumLineCount: 1
                        font: Kirigami.Theme.smallFont
                        opacity: 0.7
                    }
                }
                ColumnLayout {
                    spacing: 0
                    MoneyLabel {
                        Layout.alignment: Qt.AlignRight
                        value: row.model.amount
                        currency: row.model.currency
                        signed: true
                        colored: !row.model.internal
                        font.weight: Font.DemiBold
                        opacity: row.model.internal ? 0.55 : 1
                    }
                    QQC2.Label {
                        Layout.alignment: Qt.AlignRight
                        visible: text.length > 0
                        text: row.model.pending ? i18n("pending") : ""
                        font: Kirigami.Theme.smallFont
                        opacity: 0.7
                    }
                }
            }
        }
    }

    ListView {
        id: list

        model: TransactionsModel {
            id: transactions
            accountId: page.accountId
            bill: page.bill
            month: page.month
            kind: page.kind
            category: page.category
        }

        section.property: "dateLabel"
        section.delegate: UI.SectionHeader {}

        onAtYEndChanged: {
            if (atYEnd && transactions.canLoadMore) {
                transactions.loadMore();
            }
        }

        delegate: page.phone ? phoneRow : desktopRow

        UI.EmptyState {
            anchors.centerIn: parent
            width: parent.width - Kirigami.Units.gridUnit * 4
            visible: list.count === 0
            icon.name: transactions.searchText.length > 0 ? "edit-find" : "view-financial-list"
            readonly property bool filtered: transactions.searchText.length > 0 || transactions.month.length > 0
                                             || transactions.category.length > 0
            text: filtered ? i18n("No matching transactions") : i18n("No transactions")
            explanation: filtered ? i18n("Try another search, month or category.") : i18n("Transactions appear here after a sync.")
        }
    }
}
