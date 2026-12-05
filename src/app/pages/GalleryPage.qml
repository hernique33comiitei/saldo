// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.saldo.ui as UI

// The design system's catalog (`saldo --demo --page gallery`, on the phone
// `tools/phone-test.sh run --demo --page gallery`): every org.saldo.ui
// component in its states, to review them in light and dark on both
// platforms. A development page, reached only by --page; its texts are
// samples, not translated.
Kirigami.ScrollablePage {
    id: page

    Component.onCompleted: {
        if (UI.Platform.isPhone) {
            titleDelegate = phoneTitle;
            Kirigami.Theme.colorSet = Kirigami.Theme.View;
        }
    }
    Component {
        id: phoneTitle
        UI.PageTitle {
            text: page.title
        }
    }

    title: "Design system"

    // A titled block of the catalog.
    component Section: ColumnLayout {
        property alias title: sectionTitle.text
        Layout.fillWidth: true
        spacing: Kirigami.Units.largeSpacing
        QQC2.Label {
            id: sectionTitle
            Layout.fillWidth: true
            Layout.topMargin: Kirigami.Units.gridUnit
            font.family: "monospace"
            wrapMode: Text.Wrap
            opacity: 0.6
        }
    }

    ColumnLayout {
        spacing: Kirigami.Units.gridUnit

        Section {
            title: "Interactive (first, for adb taps): UI.Sheet · UI.ConfirmSheet · UI.Toast · UI.Select"
            Flow {
                Layout.fillWidth: true
                spacing: Kirigami.Units.smallSpacing
                UI.Button {
                    text: "Open sheet"
                    onClicked: sampleSheet.open()
                }
                UI.Button {
                    text: "Open details sheet"
                    onClicked: detailsSheet.open()
                }
                UI.Button {
                    text: "Open confirmation"
                    onClicked: sampleConfirm.open()
                }
            }
            Flow {
                Layout.fillWidth: true
                spacing: Kirigami.Units.smallSpacing
                UI.Button {
                    text: "Toast"
                    onClicked: applicationWindow().toast.show("Pluggy data exported.", UI.Toast.Positive)
                }
                UI.Button {
                    text: "Error toast"
                    onClicked: applicationWindow().toast.show("Could not write the file: the folder is read-only.", UI.Toast.Error)
                }
                UI.Button {
                    text: "Long toast"
                    onClicked: applicationWindow().toast.show("Restart Saldo to apply the language change.", UI.Toast.Information)
                }
            }
            UI.Select {
                Layout.fillWidth: true
                model: ["System default", "English", "Português (Brasil)"]
            }
        }

        Section {
            title: "UI.Card: title + action · title · tile (no title)"
            UI.Card {
                Layout.fillWidth: true
                title: "Credit limit"
                headerActions: [
                    Kirigami.Action {
                        text: "Cards"
                        icon.name: "go-next-symbolic"
                    }
                ]
                QQC2.Label {
                    text: "Content goes into a column."
                }
            }
            UI.Card {
                Layout.fillWidth: true
                title: "Spending by category"
                QQC2.Label {
                    text: "A card with a title only."
                }
            }
            UI.Card {
                Layout.fillWidth: true
                UI.IconBadge {
                    source: "view-financial-account-investment"
                }
                QQC2.Label {
                    text: "A tile: no title, no header."
                }
            }
        }

        Section {
            title: "UI.ListRow in a card (variant InCard): idle · pressed"
            UI.Card {
                Layout.fillWidth: true
                title: "Bills"
                QQC2.Label {
                    Layout.fillWidth: true
                    text: "The rows' text lines up with the title; only the pressed tint reaches into the card's padding."
                    wrapMode: Text.Wrap
                    opacity: 0.7
                }
                Repeater {
                    model: [
                        { month: "November 2026", due: "Due 10/11/2026", amount: "R$ 4.402,56", pressed: false },
                        { month: "October 2026", due: "Due 10/10/2026", amount: "R$ 4.378,34", pressed: true }
                    ]
                    delegate: UI.ListRow {
                        id: sampleRow
                        required property var modelData
                        Layout.fillWidth: true
                        variant: UI.ListRow.InCard
                        highlighted: modelData.pressed
                        contentItem: ColumnLayout {
                            spacing: Kirigami.Units.smallSpacing
                            RowLayout {
                                Layout.fillWidth: true
                                QQC2.Label {
                                    Layout.fillWidth: true
                                    text: sampleRow.modelData.month
                                }
                                QQC2.Label {
                                    text: sampleRow.modelData.amount
                                }
                            }
                            QQC2.Label {
                                Layout.fillWidth: true
                                text: sampleRow.modelData.due
                                font: Kirigami.Theme.smallFont
                                opacity: 0.7
                            }
                        }
                    }
                }
            }
        }

        Section {
            title: "UI.Badge: next to a row's text (an installment) · a long text elides first"
            RowLayout {
                Layout.fillWidth: true
                spacing: Kirigami.Units.smallSpacing
                QQC2.Label {
                    text: "Notebook Loja Tech"
                    font.weight: Font.DemiBold
                }
                UI.Badge {
                    text: "3/10"
                }
                UI.Badge {
                    text: "12/12"
                }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: Kirigami.Units.smallSpacing
                QQC2.Label {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 0
                    Layout.maximumWidth: Math.ceil(implicitWidth)
                    Layout.horizontalStretchFactor: 1000
                    text: "Geladeira frost free duplex inox da loja de eletrodomésticos do centro"
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                    maximumLineCount: 1
                }
                UI.Badge {
                    text: "10/12"
                }
                Item {
                    Layout.fillWidth: true
                    Layout.horizontalStretchFactor: 1
                }
            }
        }

        Section {
            title: "UI.StatTag: a count · positive · negative · masked · wrapped when narrow"
            Flow {
                Layout.fillWidth: true
                spacing: Kirigami.Units.smallSpacing
                UI.StatTag {
                    label: "Transactions"
                    value: "219"
                }
                UI.StatTag {
                    label: "Income"
                    value: "R$ 50.427,74"
                    tint: Kirigami.Theme.positiveTextColor
                }
                UI.StatTag {
                    label: "Expenses"
                    value: "R$ 42.305,47"
                    tint: Kirigami.Theme.negativeTextColor
                }
                UI.StatTag {
                    label: "Net"
                    value: "R$ ••••"
                }
            }
        }

        Section {
            title: "UI.IconBadge: highlight · positive · neutral · negative · disabled"
            Flow {
                Layout.fillWidth: true
                spacing: Kirigami.Units.largeSpacing
                Repeater {
                    // Color names, not colors (see TransactionsPage's totals).
                    model: ["highlightColor", "positiveTextColor", "neutralTextColor", "negativeTextColor", "disabledTextColor"]
                    delegate: UI.IconBadge {
                        required property string modelData
                        source: "view-financial-account-credit-card"
                        tint: Kirigami.Theme[modelData]
                    }
                }
            }
        }

        Section {
            title: "UI.Chip: checked · unchecked · drop-down · removable (a filter that is on; ✕ removes it) · disabled"
            Flow {
                Layout.fillWidth: true
                spacing: Kirigami.Units.smallSpacing
                UI.Chip {
                    text: "All"
                    checked: true
                }
                UI.Chip {
                    text: "Income"
                }
                UI.Chip {
                    text: "All months"
                    dropDown: true
                }
                UI.Chip {
                    id: removableChip
                    text: "Groceries"
                    checked: true
                    removable: true
                    onRemoved: {
                        text = "Category";
                        checked = false;
                        removable = false;
                        dropDown = true;
                    }
                }
                UI.Chip {
                    text: "Disabled"
                    enabled: false
                }
            }
        }

        Section {
            title: "UI.DrawerItem: active · idle"
            UI.DrawerItem {
                text: "Settings"
                iconName: "configure"
                active: true
            }
            UI.DrawerItem {
                text: "About Saldo"
                iconName: "help-about"
            }
        }

        Section {
            title: "UI.InfoRow: short value · long value wraps · long label elides"
            UI.InfoRow {
                label: "Account"
                value: "Mastercard Platinum"
            }
            UI.InfoRow {
                label: "Date"
                value: "Wednesday, December 30, 2026 at the end of the afternoon"
            }
            UI.InfoRow {
                label: "A label much too long to fit beside its value"
                value: "R$ 549,90"
            }
        }

        Section {
            title: "UI.SummaryHeader"
            UI.SummaryHeader {
                Layout.fillWidth: true
                QQC2.Label {
                    text: "Total in accounts · R$ 23.650,65"
                }
            }
        }

        Section {
            title: "UI.SectionHeader"
            UI.SectionHeader {
                Layout.fillWidth: true
                section: "Friday, November 20, 2026"
            }
        }

        Section {
            title: "UI.TabBar"
            UI.TabBar {
                Layout.fillWidth: true
                actions: [
                    Kirigami.Action {
                        text: "Overview"
                        icon.name: "view-statistics"
                        checked: true
                    },
                    Kirigami.Action {
                        text: "Accounts"
                        icon.name: "view-bank"
                    },
                    Kirigami.Action {
                        text: "Cards"
                        icon.name: "view-financial-account-credit-card"
                    }
                ]
            }
        }

        Section {
            title: "UI.Button: primary · secondary · flat · icon · disabled"
            Flow {
                Layout.fillWidth: true
                spacing: Kirigami.Units.smallSpacing
                UI.Button {
                    text: "Save"
                    variant: UI.Button.Primary
                }
                UI.Button {
                    text: "Test Connection"
                }
                UI.Button {
                    text: "Cancel"
                    variant: UI.Button.Flat
                }
                UI.Button {
                    text: "Sync Now"
                    icon.name: "view-refresh"
                }
                UI.Button {
                    text: "Disabled"
                    variant: UI.Button.Primary
                    enabled: false
                }
            }
        }

        Section {
            title: "UI.IconButton"
            Row {
                spacing: Kirigami.Units.smallSpacing
                UI.IconButton {
                    icon.name: "document-edit"
                    display: QQC2.AbstractButton.IconOnly
                    text: "Rename"
                }
                UI.IconButton {
                    icon.name: "edit-delete"
                    display: QQC2.AbstractButton.IconOnly
                    text: "Remove"
                }
            }
        }

        Section {
            title: "UI.TextField: empty · filled · error · disabled"
            UI.TextField {
                Layout.fillWidth: true
                placeholderText: "Client ID"
            }
            UI.TextField {
                Layout.fillWidth: true
                text: "3fa85f64-5717-4562-b3fc-2c963f66afa6"
            }
            UI.TextField {
                Layout.fillWidth: true
                text: "not an id"
                error: true
            }
            UI.TextField {
                Layout.fillWidth: true
                placeholderText: "Disabled"
                enabled: false
            }
        }

        Section {
            title: "UI.PasswordField · UI.SearchField · UI.TextArea"
            UI.PasswordField {
                Layout.fillWidth: true
                placeholderText: "Client Secret"
            }
            UI.SearchField {
                Layout.fillWidth: true
            }
            UI.TextArea {
                Layout.fillWidth: true
                text: "{\n  \"id\": \"3fa85f64\"\n}"
            }
        }

        Section {
            title: "UI.NumberField"
            UI.NumberField {
                from: 1
                to: 24
                value: 12
            }
        }

        Section {
            title: "UI.Switch: off · on · with text · disabled · long text"
            Flow {
                Layout.fillWidth: true
                spacing: Kirigami.Units.largeSpacing
                UI.Switch {}
                UI.Switch {
                    checked: true
                }
                UI.Switch {
                    text: "Count this card"
                    checked: true
                }
                UI.Switch {
                    enabled: false
                }
            }
            // A long text wraps on phones (with fillWidth).
            UI.Switch {
                Layout.fillWidth: true
                text: "Count this card in the overall limit, with a text long enough to wrap on a phone"
            }
        }

        Section {
            title: "UI.Banner: information · positive · warning · error"
            Repeater {
                model: [
                    { type: Kirigami.MessageType.Information, text: "Pluggy updates your banks once a day." },
                    { type: Kirigami.MessageType.Positive, text: "Connected and saved in the system keyring." },
                    { type: Kirigami.MessageType.Warning, text: "The authorization of Banco Exemplo ends in 12 days." },
                    { type: Kirigami.MessageType.Error, text: "Pluggy refused the credentials." }
                ]
                delegate: UI.Banner {
                    required property var modelData
                    Layout.fillWidth: true
                    visible: true
                    type: modelData.type
                    text: modelData.text
                }
            }
        }

        Section {
            title: "UI.Callout: with a button · narrow, the texts wrap"
            RowLayout {
                Layout.fillWidth: true
                spacing: Kirigami.Units.gridUnit
                UI.Callout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    iconName: "games-hint-symbolic"
                    iconColor: Kirigami.Theme.negativeTextColor
                    title: "You are using 92% of your limit."
                    text: "Consider spending less or raising your limit."
                    UI.Button {
                        Layout.fillWidth: true
                        text: "View cards"
                        icon.name: "view-financial-account-credit-card-symbolic"
                    }
                }
                UI.Callout {
                    Layout.preferredWidth: Kirigami.Units.gridUnit * 8
                    Layout.fillHeight: true
                    iconName: "games-hint-symbolic"
                    iconColor: Kirigami.Theme.positiveTextColor
                    title: "You are using 12% of your limit."
                    text: "There is plenty of room left."
                }
            }
        }

        Section {
            title: "UI.EmptyState · UI.BusyIndicator"
            UI.EmptyState {
                Layout.fillWidth: true
                icon.name: "view-financial-list"
                text: "No transactions"
                explanation: "Transactions appear here after a sync."
            }
            UI.BusyIndicator {
                Layout.alignment: Qt.AlignHCenter
                running: true
            }
        }

        Item {
            implicitHeight: Kirigami.Units.gridUnit
        }
    }

    UI.Sheet {
        id: sampleSheet
        title: "Rename connection"
        standardButtons: Kirigami.Dialog.Ok | Kirigami.Dialog.Cancel
        padding: Kirigami.Units.gridUnit
        ColumnLayout {
            spacing: Kirigami.Units.smallSpacing
            QQC2.Label {
                text: "Name"
            }
            UI.TextField {
                Layout.fillWidth: true
                text: "Banco Exemplo"
            }
        }
    }

    // Like a transaction's details: rows, a switch and a long text, which
    // must neither pass the sheet's sides nor scroll sideways on phones.
    UI.Sheet {
        id: detailsSheet
        title: "Notebook Loja Tech"
        standardButtons: Kirigami.Dialog.Close
        preferredWidth: Kirigami.Units.gridUnit * 24
        padding: Kirigami.Units.largeSpacing
        ColumnLayout {
            spacing: Kirigami.Units.largeSpacing
            UI.InfoRow {
                label: "Date"
                value: "Friday, December 18, 2026"
            }
            UI.InfoRow {
                label: "Account"
                value: "Mastercard Platinum"
            }
            Kirigami.Separator {
                Layout.fillWidth: true
            }
            UI.Switch {
                Layout.fillWidth: true
                text: "Transfer between my accounts"
                checked: true
            }
            QQC2.Label {
                Layout.fillWidth: true
                Layout.maximumWidth: Kirigami.Units.gridUnit * 22
                text: "Not counted as income or expense: the money only moved between your accounts."
                wrapMode: Text.Wrap
            }
        }
    }

    UI.ConfirmSheet {
        id: sampleConfirm
        title: "Remove the connection?"
        subtitle: "Its accounts and transactions leave Saldo; you can add it again later."
        standardButtons: Kirigami.Dialog.Ok | Kirigami.Dialog.Cancel
    }
}
