// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.saldo.ui as UI
import org.saldo.core

RefreshablePage {
    id: page

    readonly property bool wide: width > Kirigami.Units.gridUnit * 40
    // "yyyy-MM" picked at the top; empty = current month. Everything on this
    // page that depends on a month follows it.
    readonly property string month: monthBox.currentValue ?? ""

    // The statement behind a category of the picked month (all its expenses
    // for "Other", which has no category of its own) or behind a bar.
    function openCategory(category: string) {
        const month = page.month.length > 0 ? page.month : (FinanceSummary.months[0]?.value ?? "");
        applicationWindow().openStatement(category.length > 0
            ? { month: month, category: category }
            : { month: month, kind: TransactionsModel.Expense });
    }

    title: i18n("Overview")
    // The statement it opens sits beside it, at Kirigami's column width.
    Kirigami.ColumnView.fillWidth: true

    actions: [
        Kirigami.Action {
            text: i18n("Refresh")
            icon.name: "view-refresh"
            // No shortcuts on phones: a menu showed them over the text ("Ctrl+H").
            shortcut: Kirigami.Settings.isMobile ? "" : StandardKey.Refresh
            enabled: Credentials.configured && !SyncManager.running
            onTriggered: SyncManager.sync()
        },
        PrivacyAction {}
    ]

    header: SyncBanner {}

    ColumnLayout {
        spacing: Kirigami.Units.gridUnit

        NoDataMessage {
            Layout.fillWidth: true
            Layout.topMargin: Kirigami.Units.gridUnit * 4
        }

        RowLayout {
            Layout.fillWidth: true
            visible: FinanceSummary.hasData && monthBox.count > 0
            spacing: Kirigami.Units.smallSpacing

            QQC2.Label {
                text: i18n("Month:")
            }
            UI.Select {
                id: monthBox

                // The list is rebuilt after every sync; keep the month the
                // user picked instead of jumping back to the latest one.
                property string chosen

                model: FinanceSummary.months
                textRole: "text"
                valueRole: "value"
                onActivated: chosen = currentValue
                onModelChanged: Qt.callLater(() => {
                    if (chosen.length > 0) {
                        currentIndex = Math.max(0, indexOfValue(chosen));
                    }
                })
            }
        }

        GridLayout {
            Layout.fillWidth: true
            visible: FinanceSummary.hasData
            columns: page.width > Kirigami.Units.gridUnit * 30 ? 3 : 1
            columnSpacing: Kirigami.Units.gridUnit
            rowSpacing: Kirigami.Units.gridUnit

            StatCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1
                label: i18n("In accounts")
                iconName: "view-bank"
                value: FinanceSummary.totalCash
                warnNegative: true
                caption: FinanceSummary.nextBills > 0.005
                         ? i18np("%1 account · %2 after the next bills", "%1 accounts · %2 after the next bills", FinanceSummary.accountCount,
                                 Config.privacyMode ? Money.masked : Money.format(FinanceSummary.afterNextBills))
                         : i18np("%1 account", "%1 accounts", FinanceSummary.accountCount)
            }
            StatCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1
                label: i18n("Invested")
                iconName: "view-financial-account-investment"
                value: FinanceSummary.totalInvested
                caption: i18np("%1 investment", "%1 investments", FinanceSummary.investmentCount)
            }
            StatCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1
                label: i18n("Next bills")
                iconName: "view-financial-account-credit-card"
                value: FinanceSummary.nextBills
                caption: FinanceSummary.nextBillDue.getTime && !isNaN(FinanceSummary.nextBillDue.getTime())
                         ? i18n("due %1", Money.shortDate(FinanceSummary.nextBillDue))
                         : i18np("%1 card", "%1 cards", FinanceSummary.cardCount)
            }
        }

        GridLayout {
            Layout.fillWidth: true
            visible: FinanceSummary.hasData
            // Side by side only while the spending chart keeps its legend beside
            // the ring; stacked, it grows taller and the limit card beside it
            // would stretch into empty space.
            columns: page.wide && (width - columnSpacing) / 2 - Kirigami.Units.gridUnit * 2 >= spendingDonut.minimumHorizontalWidth ? 2 : 1
            columnSpacing: Kirigami.Units.gridUnit
            rowSpacing: Kirigami.Units.gridUnit

            UI.Card {
                id: limitCard

                // Decided from the card's width (set by the page, not by this
                // content), so the layout cannot feed back into itself. The ring
                // beside the numbers (a line between them) when both fit, above
                // them on narrow windows; the hint beside both when it also
                // fits, under them otherwise.
                readonly property real innerWidth: width - leftPadding - rightPadding
                readonly property real ringAndNumbersWidth: limitDonut.implicitWidth + limitNumbers.implicitWidth + limitRow.columnSpacing * 2 + 1
                readonly property bool ringBeside: innerWidth >= ringAndNumbersWidth
                readonly property real hintWidth: Math.max(Kirigami.Units.gridUnit * 11, innerWidth / 3)
                readonly property bool hintBeside: innerWidth >= ringAndNumbersWidth + limitLayout.columnSpacing + hintWidth

                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1
                title: i18n("Credit limit")
                visible: FinanceSummary.cardCount > 0

                GridLayout {
                    id: limitLayout
                    Layout.fillWidth: true
                    columns: limitCard.hintBeside ? 2 : 1
                    columnSpacing: Kirigami.Units.gridUnit
                    rowSpacing: Kirigami.Units.gridUnit

                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.alignment: Qt.AlignTop
                        spacing: Kirigami.Units.gridUnit

                        GridLayout {
                            id: limitRow
                            Layout.fillWidth: true
                            columns: limitCard.ringBeside ? 4 : 1
                            columnSpacing: Kirigami.Units.largeSpacing * 2
                            rowSpacing: Kirigami.Units.largeSpacing

                            // Stacked: each item keeps its own size, centered in
                            // the card (the filler below makes the column full
                            // width).
                            LimitDonut {
                                id: limitDonut
                                Layout.alignment: Qt.AlignHCenter | Qt.AlignVCenter
                                used: FinanceSummary.cardUsed
                                limit: FinanceSummary.cardLimit
                            }
                            Kirigami.Separator {
                                visible: limitCard.ringBeside
                                Layout.preferredHeight: limitNumbers.implicitHeight
                                Layout.alignment: Qt.AlignVCenter
                            }
                            // The total first and larger, then what is used and
                            // what is left, each with the color of its part of
                            // the ring (fixed items: theme colors never go into a
                            // model). Amounts right-aligned, a grid unit from the
                            // longest label.
                            ColumnLayout {
                                id: limitNumbers
                                // Its own width (a layout fills by default): beside,
                                // the amounts stay near their labels; stacked, it is
                                // centered under the ring.
                                Layout.fillWidth: false
                                Layout.alignment: limitCard.ringBeside ? Qt.AlignVCenter : Qt.AlignHCenter
                                spacing: 0

                                QQC2.Label {
                                    text: i18n("Total limit")
                                    opacity: 0.8
                                }
                                MoneyLabel {
                                    value: FinanceSummary.cardLimit
                                    font.pointSize: Kirigami.Theme.defaultFont.pointSize * UI.Tokens.fontMoneyHeadline
                                    font.weight: Font.DemiBold
                                }
                                GridLayout {
                                    Layout.fillWidth: true
                                    Layout.topMargin: Kirigami.Units.largeSpacing
                                    columns: 3
                                    columnSpacing: Kirigami.Units.largeSpacing
                                    rowSpacing: Kirigami.Units.smallSpacing

                                    Rectangle {
                                        implicitWidth: Kirigami.Units.smallSpacing * 2
                                        implicitHeight: implicitWidth
                                        radius: width / 2
                                        color: limitDonut.usageColor
                                    }
                                    QQC2.Label {
                                        Layout.fillWidth: true
                                        text: i18n("Used")
                                    }
                                    MoneyLabel {
                                        Layout.alignment: Qt.AlignRight
                                        Layout.leftMargin: Kirigami.Units.gridUnit - Kirigami.Units.largeSpacing
                                        value: FinanceSummary.cardUsed
                                    }
                                    Rectangle {
                                        implicitWidth: Kirigami.Units.smallSpacing * 2
                                        implicitHeight: implicitWidth
                                        radius: width / 2
                                        color: limitDonut.trackColor
                                    }
                                    QQC2.Label {
                                        Layout.fillWidth: true
                                        text: i18n("Available")
                                    }
                                    MoneyLabel {
                                        Layout.alignment: Qt.AlignRight
                                        Layout.leftMargin: Kirigami.Units.gridUnit - Kirigami.Units.largeSpacing
                                        value: FinanceSummary.cardAvailable
                                    }
                                }
                            }
                            // Beside: the room right of the numbers. Stacked: a
                            // zero-height last row that makes the column full width.
                            Item {
                                Layout.fillWidth: true
                            }
                        }

                        LimitBar {
                            Layout.fillWidth: true
                            Layout.preferredHeight: UI.Tokens.barThickness
                            ratio: FinanceSummary.cardUsedRatio
                            trackColor: limitDonut.trackColor
                        }
                    }

                    // What the share means, in the ring's color: the same steps
                    // as the ring (half, 80%). The way to the cards goes in it
                    // (as a button in the card's header, it sat apart from all of
                    // this in the corner).
                    UI.Callout {
                        Layout.fillWidth: !limitCard.hintBeside
                        Layout.preferredWidth: limitCard.hintBeside ? limitCard.hintWidth : -1
                        Layout.fillHeight: limitCard.hintBeside
                        iconName: "games-hint-symbolic"
                        iconColor: limitDonut.usageColor
                        title: i18n("You are using %1 of your limit.", Money.percent(limitDonut.ratio))
                        text: limitDonut.ratio >= 0.8 ? i18n("Consider spending less or raising your limit.")
                              : limitDonut.ratio >= 0.5 ? i18n("More than half of it is in use: keep an eye on new purchases.")
                              : i18n("There is plenty of room left.")

                        UI.Button {
                            Layout.fillWidth: limitCard.hintBeside
                            text: i18n("View cards")
                            icon.name: "view-financial-account-credit-card-symbolic"
                            onClicked: applicationWindow().showPage("cards")
                        }
                    }
                }
            }

            UI.Card {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1
                title: i18n("Spending by category")

                CategoryDonut {
                    id: spendingDonut
                    Layout.fillWidth: true
                    visible: spending.count > 0
                    legendSpacing: 0
                    // Each category opens its transactions of the month. A
                    // light line between rows, so each number reads with its
                    // name.
                    legendDelegate: ColumnLayout {
                        id: legendRow
                        required property int index
                        required property string category
                        required property string name
                        required property real amount
                        required property real ratio
                        required property var change

                        Layout.fillWidth: true
                        spacing: 0

                        UI.ListRow {
                            Layout.fillWidth: true
                            variant: UI.ListRow.InCard
                            onClicked: page.openCategory(legendRow.category)
                            contentItem: RowLayout {
                                spacing: Kirigami.Units.smallSpacing
                                Rectangle {
                                    implicitWidth: Kirigami.Units.smallSpacing * 2
                                    implicitHeight: implicitWidth
                                    radius: width / 2
                                    color: spendingDonut.colorAt(legendRow.index)
                                }
                                QQC2.Label {
                                    Layout.fillWidth: true
                                    text: legendRow.name
                                    elide: Text.ElideRight
                                }
                                QQC2.Label {
                                    text: Money.percent(legendRow.ratio)
                                    opacity: 0.7
                                    font.features: { "tnum": 1 }
                                }
                                // Against the month before; room kept, so the
                                // amounts line up whether a row has one or not.
                                ChangeLabel {
                                    Layout.minimumWidth: Kirigami.Units.gridUnit * 2.5
                                    horizontalAlignment: Text.AlignRight
                                    visible: true
                                    change: legendRow.change
                                }
                                MoneyLabel {
                                    Layout.minimumWidth: Kirigami.Units.gridUnit * 5
                                    horizontalAlignment: Text.AlignRight
                                    value: legendRow.amount
                                }
                            }
                        }
                        Kirigami.Separator {
                            Layout.fillWidth: true
                            visible: legendRow.index < spending.count - 1
                            weight: Kirigami.Separator.Weight.Light
                        }
                    }
                    model: CategorySpendModel {
                        id: spending
                        month: page.month
                    }
                }

                QQC2.Label {
                    Layout.fillWidth: true
                    visible: spending.count === 0
                    text: i18n("No expenses in this month.")
                    horizontalAlignment: Text.AlignHCenter
                    opacity: 0.7
                }
            }
        }

        GridLayout {
            Layout.fillWidth: true
            visible: FinanceSummary.hasData
            columns: page.wide ? 2 : 1
            columnSpacing: Kirigami.Units.gridUnit
            rowSpacing: Kirigami.Units.gridUnit

            UI.Card {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1
                title: i18n("Income and expenses")

                // Totals of the picked month (its pair of bars is the last one),
                // doubling as the chart's legend. A Flow, so the second one
                // drops below the first on narrow windows instead of pushing the
                // card (and the chart) wider than the window.
                Flow {
                    Layout.fillWidth: true
                    spacing: Kirigami.Units.smallSpacing

                    Repeater {
                        // Colors by name, looked up in the delegate: a model holding the
                        // colors themselves is rebuilt when they change, while Kirigami
                        // is still handing them out, and the app crashed.
                        model: [
                            { name: i18n("Income in the month"), value: cashflow.endIncome, colorRole: "positiveTextColor" },
                            { name: i18n("Expenses in the month"), value: cashflow.endExpense, colorRole: "negativeTextColor" }
                        ]
                        delegate: Item {
                            id: total
                            required property var modelData
                            required property int index
                            // The gap goes after the first total only: room after
                            // the last one made the pair wrap on phones although
                            // both fit.
                            implicitWidth: totalColumn.implicitWidth + (index === 0 ? Kirigami.Units.gridUnit * 2 : 0)
                            implicitHeight: totalColumn.implicitHeight

                            ColumnLayout {
                                id: totalColumn
                                spacing: 0
                                RowLayout {
                                    spacing: Kirigami.Units.smallSpacing
                                    Rectangle {
                                        implicitWidth: Kirigami.Units.smallSpacing * 2
                                        implicitHeight: implicitWidth
                                        radius: width / 2
                                        color: Kirigami.Theme[total.modelData.colorRole]
                                    }
                                    QQC2.Label {
                                        text: total.modelData.name
                                        font: Kirigami.Theme.smallFont
                                        opacity: 0.8
                                    }
                                }
                                MoneyLabel {
                                    value: total.modelData.value
                                    font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.25
                                    font.weight: Font.DemiBold
                                }
                            }
                        }
                    }
                }

                MonthInsights {
                    Layout.fillWidth: true
                    cashflow: cashflow
                }

                CashflowChart {
                    Layout.fillWidth: true
                    showLegend: false
                    // A bar opens that month's income or expenses.
                    clickable: true
                    onBarClicked: (month, income) => applicationWindow().openStatement({
                        month: month,
                        kind: income ? TransactionsModel.Income : TransactionsModel.Expense
                    })
                    model: CashflowModel {
                        id: cashflow
                        months: 6
                        endMonth: page.month
                    }
                }
            }

            UI.Card {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1
                title: i18n("Balance in accounts, last 90 days")
                visible: FinanceSummary.accountCount > 0
                BalanceChart {
                    Layout.fillWidth: true
                    Layout.preferredHeight: Kirigami.Units.gridUnit * 10
                    model: BalanceHistoryModel {
                        id: balance
                        days: 90
                    }
                }
                QQC2.Label {
                    Layout.fillWidth: true
                    // Snapshots exist only since Saldo started recording.
                    visible: balance.count >= 2 && (Date.now() - balance.firstDay.getTime()) / 86400000 < balance.days - 1
                    text: i18n("Saldo records the balance once a day; the history starts on %1.", Money.shortDate(balance.firstDay))
                    wrapMode: Text.Wrap
                    font: Kirigami.Theme.smallFont
                    opacity: 0.7
                }
            }
        }

        SyncStatusLabel {
            Layout.fillWidth: true
            Layout.bottomMargin: Kirigami.Units.largeSpacing
        }
    }
}
