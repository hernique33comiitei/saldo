// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.saldo.ui as UI
import org.saldo.core

Kirigami.ScrollablePage {
    id: page

    // Phones: a large bold title in the header (PhoneTitle), and the View
    // colors, which the header, the tabs and the drawer share there (list
    // pages took them and the others the Window ones: two greys).
    Component.onCompleted: {
        if (Kirigami.Settings.isMobile) {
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

    property string accountId
    // Row of AccountsModel (see its roles). The caller passes the row it has
    // for a quick first paint; it is refreshed from `cards` after every reload.
    property var card: ({})

    AccountsModel {
        id: cards
        type: "CREDIT"
        onReloaded: {
            for (let i = 0; i < count; ++i) {
                const row = get(i);
                if (row.accountId === page.accountId) {
                    page.card = row;
                    return;
                }
            }
        }
    }

    readonly property bool wide: width > Kirigami.Units.gridUnit * 36
    readonly property bool hasLastBill: (card.lastBillTotal ?? 0) > 0 && (card.lastBillDueLabel ?? "").length > 0

    function amount(value) {
        return Config.privacyMode ? Money.masked : Money.format(value);
    }
    // "+12%" / "−5%": empty when there is no bill before to compare.
    function signedChange(change) {
        if (change === undefined || change === null) {
            return "";
        }
        return (change >= 0 ? "+" : "−") + Money.percent(Math.abs(change));
    }
    // "+12% vs. previous"
    function changeText(change) {
        const signed = signedChange(change);
        return signed.length > 0 ? i18nc("bill compared with the one before; %1 signed percentage", "%1 vs. previous", signed) : "";
    }
    // The transactions of one bill (TransactionsModel.bill: an id, "open" or "future").
    function openBill(bill, title) {
        applicationWindow().pageStack.push(transactionsComponent, {
            accountId: page.accountId,
            bill: bill,
            title: title
        });
    }

    // The last bill's due date, and how far it is while it is still to pay.
    readonly property string lastDueText: {
        const label = card.lastBillDueLabel ?? "";
        const days = card.lastBillDueIn;
        if (days === undefined || days === null || days < 0 || (card.lastBillPaid ?? false)) {
            return label;
        }
        if (days === 0) {
            return i18nc("@label bill due date; %1 date", "%1 · today", label);
        }
        return i18ncp("@label bill due date; %2 date, %1 days from today", "%2 · in %1 day", "%2 · in %1 days", days, label);
    }

    // "Label ........ value", like the rows of the overview cards.
    component InfoRow: RowLayout {
        property alias label: labelText.text
        property alias value: valueText.text
        property alias valueColor: valueText.color

        Layout.fillWidth: true
        spacing: Kirigami.Units.largeSpacing

        QQC2.Label {
            id: labelText
            Layout.fillWidth: true
            elide: Text.ElideRight
            opacity: 0.8
        }
        QQC2.Label {
            id: valueText
            font.features: { "tnum": 1 }
        }
    }

    // The headline amount of a bill card.
    component BigAmount: MoneyLabel {
        Layout.fillWidth: true
        font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.5
        font.weight: Font.DemiBold
        elide: Text.ElideRight
    }

    title: card.name ?? i18n("Credit Card")

    actions: [
        Kirigami.Action {
            text: i18n("Transactions")
            icon.name: "view-financial-list"
            // Icon only on phones, like every page: with its text it did not fit
            // beside the title and flipped in and out of the overflow menu.
            displayHint: Kirigami.Settings.isMobile ? Kirigami.DisplayHint.IconOnly : Kirigami.DisplayHint.NoPreference
            onTriggered: applicationWindow().pageStack.push(transactionsComponent, {
                accountId: page.accountId,
                title: page.card.name
            })
        }
    ]

    ColumnLayout {
        spacing: Kirigami.Units.gridUnit

        // Which card, and how much of its limit is taken: a card with no title.
        UI.Card {
            Layout.fillWidth: true

            CardContent {
                Layout.fillWidth: true
                name: page.card.name ?? ""
                numberLabel: page.card.numberLabel ?? ""
                cardLabel: page.card.cardLabel ?? ""
                institution: page.card.institution ?? ""
                limit: page.card.creditLimit ?? 0
                used: page.card.usedCredit ?? 0
                available: page.card.availableCreditLimit ?? 0
                ratio: page.card.usedRatio ?? 0
                sharedLimit: page.card.sharedLimit ?? false
                included: Config.excludedCardIds.indexOf(page.accountId) < 0
            }
            QQC2.Label {
                Layout.fillWidth: true
                visible: (page.card.creditLimit ?? 0) > 0
                text: i18n("“Used” is everything not paid yet, future installments included.")
                wrapMode: Text.Wrap
                font: Kirigami.Theme.smallFont
                opacity: 0.7
            }
            UI.Switch {
                text: i18n("Count this card in the overall limit")
                checked: Config.excludedCardIds.indexOf(page.accountId) < 0
                onToggled: Config.setCardIncluded(page.accountId, checked)
            }
        }

        GridLayout {
            Layout.fillWidth: true
            columns: page.wide ? 2 : 1
            columnSpacing: Kirigami.Units.gridUnit
            rowSpacing: Kirigami.Units.gridUnit

            // Purchases not on any closed bill yet.
            UI.Card {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: Kirigami.Units.gridUnit * 10
                title: i18n("Current bill (open)")
                // Its transactions: a header link, aligned like the other cards' links.
                headerActions: (page.card.billKnown ?? false) ? [openBillAction] : []

                BigAmount {
                    visible: page.card.billKnown ?? false
                    value: page.card.currentBill ?? 0
                }
                QQC2.Label {
                    Layout.fillWidth: true
                    visible: !(page.card.billKnown ?? false)
                    text: i18n("This institution does not tell which purchases are on the open bill.")
                    wrapMode: Text.Wrap
                    opacity: 0.7
                }
                InfoRow {
                    label: i18n("Closes around")
                    value: page.card.currentBillCloseLabel || "—"
                }
                InfoRow {
                    label: i18n("Due around")
                    value: page.card.currentBillDueLabel || "—"
                }
                // Installments listed for the bills after this one.
                InfoRow {
                    visible: (page.card.futureInstallments ?? 0) > 0.005
                    label: i18nc("@label installments of past purchases still to be billed", "Future installments")
                    value: page.amount(page.card.futureInstallments ?? 0)
                }
            }

            UI.Card {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: Kirigami.Units.gridUnit * 10
                visible: page.hasLastBill
                title: i18n("Last closed bill")

                BigAmount {
                    value: page.card.lastBillTotal ?? 0
                }
                InfoRow {
                    label: i18n("Due on")
                    value: page.lastDueText
                }
                InfoRow {
                    visible: value.length > 0
                    label: i18n("Compared with the bill before")
                    value: page.signedChange(page.card.lastBillChange)
                }
                InfoRow {
                    label: i18n("Minimum payment")
                    value: page.amount(page.card.minimumPayment ?? 0)
                }
                InfoRow {
                    label: i18n("Status")
                    value: (page.card.lastBillPaid ?? false) ? i18n("Paid")
                         : (page.card.lastBillOverdue ?? false) ? i18n("No payment found yet")
                         : i18n("%1 still to pay", page.amount(page.card.closedToPay ?? 0))
                    valueColor: (page.card.lastBillPaid ?? false) ? Kirigami.Theme.positiveTextColor : Kirigami.Theme.neutralTextColor
                }
            }
        }

        // What later bills already carry: installments of past purchases,
        // by the bill they fall on.
        UI.Card {
            Layout.fillWidth: true
            visible: (page.card.futureBills ?? []).length > 0
            title: i18nc("@title:group installments of past purchases still to be billed", "Future installments")
            headerActions: [
                Kirigami.Action {
                    text: i18n("Transactions")
                    icon.name: "go-next-symbolic"
                    onTriggered: page.openBill("future", i18nc("@title page of installments still to be billed", "Future Installments"))
                }
            ]

            Repeater {
                model: page.card.futureBills ?? []
                delegate: InfoRow {
                    required property var modelData
                    label: i18ncp("@label a later bill: its month, how many installments it has", "%2 · %1 installment", "%2 · %1 installments",
                                  modelData.count, modelData.monthLabel)
                    value: page.amount(modelData.amount)
                }
            }
        }

        UI.Card {
            Layout.fillWidth: true
            title: i18n("Bills")

            // The last six closed bills and the open one; a bar opens its transactions.
            BillsChart {
                Layout.fillWidth: true
                visible: billChart.closedCount > 0
                model: BillChartModel {
                    id: billChart
                    accountId: page.accountId
                }
                onBillClicked: bill => page.openBill(bill.billId, bill.isOpen ? i18nc("@title page of the open card bill", "Open Bill") : bill.title)
            }

            Repeater {
                model: BillsModel {
                    id: bills
                    accountId: page.accountId
                }
                delegate: UI.ListRow {
                    id: billRow
                    required property var model

                    Layout.fillWidth: true
                    onClicked: page.openBill(billRow.model.billId, billRow.model.title)

                    contentItem: ColumnLayout {
                        spacing: Kirigami.Units.smallSpacing

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Kirigami.Units.largeSpacing
                            QQC2.Label {
                                Layout.fillWidth: true
                                text: billRow.model.monthLabel
                                elide: Text.ElideRight
                            }
                            MoneyLabel {
                                value: billRow.model.totalAmount
                                currency: billRow.model.currency
                            }
                        }
                        Item {
                            Layout.fillWidth: true
                            implicitHeight: Kirigami.Units.smallSpacing
                            Rectangle {
                                width: parent.width * (bills.maxValue > 0 ? billRow.model.totalAmount / bills.maxValue : 0)
                                height: parent.height
                                radius: height / 2
                                color: Kirigami.Theme.highlightColor
                                opacity: 0.6
                            }
                        }
                        QQC2.Label {
                            Layout.fillWidth: true
                            text: [i18n("Closed %1 · due %2", billRow.model.closingLabel || "—", billRow.model.dueLabel || "—"),
                                   page.changeText(billRow.model.change)].filter(part => part.length > 0).join(" · ")
                            wrapMode: Text.Wrap
                            font: Kirigami.Theme.smallFont
                            opacity: 0.7
                        }
                    }
                }
            }

            QQC2.Label {
                Layout.fillWidth: true
                visible: bills.count === 0
                text: i18n("This institution does not share past bills through Pluggy.")
                wrapMode: Text.Wrap
                opacity: 0.7
            }
        }
    }

    Kirigami.Action {
        id: openBillAction
        text: i18n("Transactions")
        icon.name: "go-next-symbolic"
        onTriggered: page.openBill("open", i18nc("@title page of the open card bill", "Open Bill"))
    }

    Component {
        id: transactionsComponent
        TransactionsPage {}
    }
}
