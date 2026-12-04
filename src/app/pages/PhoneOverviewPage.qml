// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.saldo.ui as UI
import org.kde.quickcharts as Charts
import org.saldo.core

// The overview on phones (Main.qml picks it there; OverviewPage is the
// desktop's): a headline card, the months as chips, tiles and one column of
// cards. Same data and month rules as OverviewPage.
RefreshablePage {
    id: page

    // The month the user picked ("yyyy-MM"); kept across syncs, which rebuild
    // the list. Empty = the newest month.
    property string chosenMonth
    // Everything on this page that depends on a month follows it.
    readonly property string month: {
        const months = FinanceSummary.months;
        if (chosenMonth.length > 0 && months.some(entry => entry.value === chosenMonth)) {
            return chosenMonth;
        }
        return months.length > 0 ? months[0].value : "";
    }

    title: i18n("Overview")

    actions: [
        Kirigami.Action {
            text: i18n("Refresh")
            icon.name: "view-refresh"
            displayHint: Kirigami.DisplayHint.IconOnly
            enabled: Credentials.configured && !SyncManager.running
            onTriggered: SyncManager.sync()
        },
        PrivacyAction {}
    ]

    header: SyncBanner {}

    // The statement behind a category of the picked month (all its expenses
    // for "Other", which has no category of its own).
    function openCategory(category: string) {
        const month = page.month.length > 0 ? page.month : (FinanceSummary.months[0]?.value ?? "");
        applicationWindow().openStatement(category.length > 0
            ? { month: month, category: category }
            : { month: month, kind: TransactionsModel.Expense });
    }

    ColumnLayout {
        spacing: Kirigami.Units.gridUnit

        CashflowModel {
            id: cashflow
            months: 6
            endMonth: page.month
        }

        NoDataMessage {
            Layout.fillWidth: true
            Layout.topMargin: Kirigami.Units.gridUnit * 4
        }

        BalanceHero {
            Layout.fillWidth: true
            visible: FinanceSummary.hasData
            balance: FinanceSummary.totalCash
            caption: i18np("%1 account", "%1 accounts", FinanceSummary.accountCount)
            afterBills: FinanceSummary.afterNextBills
            showAfterBills: FinanceSummary.nextBills > 0.005
            income: cashflow.endIncome
            expense: cashflow.endExpense
        }

        // The months as chips, scrolling sideways past the page's margins.
        ListView {
            id: monthChips
            Layout.fillWidth: true
            Layout.leftMargin: -page.leftPadding
            Layout.rightMargin: -page.rightPadding
            implicitHeight: contentItem.childrenRect.height
            visible: FinanceSummary.hasData && count > 0
            orientation: ListView.Horizontal
            spacing: Kirigami.Units.smallSpacing
            leftMargin: page.leftPadding
            rightMargin: page.rightPadding
            clip: true
            model: FinanceSummary.months
            delegate: UI.Chip {
                required property var modelData
                text: modelData.text
                checked: modelData.value === page.month
                onClicked: page.chosenMonth = modelData.value
            }
        }

        // Two headline tiles side by side.
        GridLayout {
            Layout.fillWidth: true
            visible: FinanceSummary.hasData
            columns: 2
            columnSpacing: Kirigami.Units.largeSpacing
            rowSpacing: Kirigami.Units.largeSpacing

            Repeater {
                // Colors by name, looked up in the delegate: a model holding the
                // colors themselves is rebuilt when they change, while Kirigami
                // is still handing them out, and the app crashed.
                model: [
                    {
                        title: i18n("Invested"),
                        icon: "view-financial-account-investment",
                        value: FinanceSummary.totalInvested,
                        caption: i18np("%1 investment", "%1 investments", FinanceSummary.investmentCount),
                        tintRole: "highlightColor"
                    },
                    {
                        title: i18n("Next bills"),
                        icon: "view-financial-account-credit-card",
                        value: FinanceSummary.nextBills,
                        caption: FinanceSummary.nextBillDue.getTime && !isNaN(FinanceSummary.nextBillDue.getTime())
                                 ? i18n("due %1", Money.shortDate(FinanceSummary.nextBillDue))
                                 : i18np("%1 card", "%1 cards", FinanceSummary.cardCount),
                        tintRole: "neutralTextColor"
                    }
                ]
                delegate: UI.Card {
                    id: tile
                    required property var modelData

                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredWidth: 1
                    padding: Kirigami.Units.largeSpacing * 1.5

                    UI.IconBadge {
                        source: tile.modelData.icon
                        tint: Kirigami.Theme[tile.modelData.tintRole]
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0
                        QQC2.Label {
                            Layout.fillWidth: true
                            text: tile.modelData.title
                            elide: Text.ElideRight
                            opacity: 0.8
                        }
                        MoneyLabel {
                            Layout.fillWidth: true
                            value: tile.modelData.value
                            font.pointSize: Kirigami.Theme.defaultFont.pointSize * UI.Tokens.fontMoneyMedium
                            font.weight: Font.Bold
                            fontSizeMode: Text.HorizontalFit
                            minimumPointSize: Kirigami.Theme.defaultFont.pointSize * 0.8
                        }
                        // Wrapped, not cut: with Android's fonts a half-width
                        // tile cut "4 investimentos" and "vence 10/12/2026".
                        QQC2.Label {
                            Layout.fillWidth: true
                            text: tile.modelData.caption
                            wrapMode: Text.Wrap
                            font: Kirigami.Theme.smallFont
                            opacity: 0.7
                        }
                    }
                }
            }
        }

        // Recurring charges (the Planning section: no tab of its own), with
        // the latest price increase.
        RecurringModel {
            id: recurring
        }
        UI.Card {
            Layout.fillWidth: true
            visible: FinanceSummary.hasData && recurring.expenseCount > 0
            title: i18n("Recurring")
            headerActions: [
                Kirigami.Action {
                    text: i18nc("@action:button open the recurring charges page", "See All")
                    icon.name: "go-next-symbolic"
                    onTriggered: applicationWindow().showPage("recurring")
                }
            ]

            RowLayout {
                Layout.fillWidth: true
                spacing: Kirigami.Units.largeSpacing
                UI.IconBadge {
                    source: "media-playlist-repeat"
                    tint: Kirigami.Theme.neutralTextColor
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0
                    MoneyLabel {
                        Layout.fillWidth: true
                        value: recurring.monthlyExpenses
                        font.pointSize: Kirigami.Theme.defaultFont.pointSize * UI.Tokens.fontMoneyMedium
                        font.weight: Font.Bold
                        fontSizeMode: Text.HorizontalFit
                        minimumPointSize: Kirigami.Theme.defaultFont.pointSize * 0.8
                    }
                    QQC2.Label {
                        Layout.fillWidth: true
                        text: i18np("per month · %1 subscription or bill", "per month · %1 subscriptions and bills", recurring.expenseCount)
                        wrapMode: Text.Wrap
                        font: Kirigami.Theme.smallFont
                        opacity: 0.7
                    }
                }
            }
            QQC2.Label {
                Layout.fillWidth: true
                visible: recurring.increases.length > 0
                text: recurring.increases.length > 0
                      ? i18nc("@info a recurring charge's price went up: name, change", "%1 went up %2", recurring.increases[0].name,
                              Money.signedPercent(recurring.increases[0].change))
                      : ""
                wrapMode: Text.Wrap
                color: Kirigami.Theme.neutralTextColor
            }
        }

        // Credit limit as a bar: used and available above it, the share and
        // the total below.
        UI.Card {
            Layout.fillWidth: true
            visible: FinanceSummary.hasData && FinanceSummary.cardCount > 0
            title: i18n("Credit limit")
            headerActions: [
                Kirigami.Action {
                    text: i18n("Cards")
                    icon.name: "go-next-symbolic"
                    onTriggered: applicationWindow().showPage("cards")
                }
            ]

            RowLayout {
                Layout.fillWidth: true
                spacing: Kirigami.Units.largeSpacing
                Repeater {
                    model: [
                        { name: i18n("Used"), value: FinanceSummary.cardUsed, alignment: Qt.AlignLeft },
                        { name: i18n("Available"), value: FinanceSummary.cardAvailable, alignment: Qt.AlignRight }
                    ]
                    delegate: ColumnLayout {
                        id: limitPart
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        spacing: 0
                        QQC2.Label {
                            Layout.fillWidth: true
                            horizontalAlignment: limitPart.modelData.alignment === Qt.AlignRight ? Text.AlignRight : Text.AlignLeft
                            text: limitPart.modelData.name
                            elide: Text.ElideRight
                            opacity: 0.8
                        }
                        MoneyLabel {
                            Layout.fillWidth: true
                            horizontalAlignment: limitPart.modelData.alignment === Qt.AlignRight ? Text.AlignRight : Text.AlignLeft
                            value: limitPart.modelData.value
                            font.pointSize: Kirigami.Theme.defaultFont.pointSize * UI.Tokens.fontMoneyMedium
                            font.weight: Font.Bold
                            fontSizeMode: Text.HorizontalFit
                            minimumPointSize: Kirigami.Theme.defaultFont.pointSize * 0.8
                        }
                    }
                }
            }
            LimitBar {
                Layout.fillWidth: true
                Layout.preferredHeight: UI.Tokens.barThickness
                ratio: FinanceSummary.cardUsedRatio
            }
            // The share and the total side by side when both fit, one under
            // the other otherwise: at 360 dp the share came out as "49% u…".
            GridLayout {
                id: limitFooter
                Layout.fillWidth: true
                columns: width >= usedShare.implicitWidth + limitTotal.implicitWidth + columnSpacing ? 2 : 1
                columnSpacing: Kirigami.Units.largeSpacing
                rowSpacing: 0
                QQC2.Label {
                    id: usedShare
                    Layout.fillWidth: true
                    text: i18n("%1% used", Math.round(FinanceSummary.cardUsedRatio * 100))
                    wrapMode: Text.Wrap
                    font: Kirigami.Theme.smallFont
                    opacity: 0.8
                }
                RowLayout {
                    id: limitTotal
                    spacing: Kirigami.Units.largeSpacing
                    QQC2.Label {
                        text: i18n("Total limit")
                        font: Kirigami.Theme.smallFont
                        opacity: 0.8
                    }
                    MoneyLabel {
                        value: FinanceSummary.cardLimit
                        font: Kirigami.Theme.smallFont
                        opacity: 0.8
                    }
                }
            }
        }

        // Spending: one row per category, its share as a bar.
        UI.Card {
            Layout.fillWidth: true
            visible: FinanceSummary.hasData
            title: i18n("Spending by category")

            Charts.ColorGradientSource {
                id: categoryColors
                baseColor: Kirigami.Theme.highlightColor
                itemCount: Math.max(1, spending.count)
            }

            Repeater {
                model: CategorySpendModel {
                    id: spending
                    month: page.month
                }
                // A row per category: it opens the category's transactions
                // of the month ("Other": all of its expenses).
                delegate: UI.ListRow {
                    id: categoryRow
                    required property int index
                    required property string category
                    required property string name
                    required property real amount
                    required property real ratio
                    required property string iconName
                    required property var change
                    readonly property color tint: categoryColors.colors[index] ?? Kirigami.Theme.highlightColor

                    Layout.fillWidth: true
                    variant: UI.ListRow.InCard
                    onClicked: page.openCategory(categoryRow.category)

                    contentItem: RowLayout {
                        spacing: Kirigami.Units.largeSpacing

                        UI.IconBadge {
                            source: categoryRow.iconName
                            tint: categoryRow.tint
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: Kirigami.Units.smallSpacing
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: Kirigami.Units.smallSpacing
                                QQC2.Label {
                                    Layout.fillWidth: true
                                    text: categoryRow.name
                                    font.weight: Font.DemiBold
                                    elide: Text.ElideRight
                                }
                                QQC2.Label {
                                    text: Money.percent(categoryRow.ratio)
                                    font.features: { "tnum": 1 }
                                    opacity: 0.7
                                }
                                MoneyLabel {
                                    value: categoryRow.amount
                                }
                            }
                            // The category's share of the month's spending, and
                            // its change against the month before.
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: Kirigami.Units.smallSpacing
                                Item {
                                    Layout.fillWidth: true
                                    implicitHeight: Kirigami.Units.smallSpacing * 1.5
                                    Rectangle {
                                        anchors.fill: parent
                                        radius: height / 2
                                        color: UI.Tokens.tint(Kirigami.Theme.backgroundColor, Kirigami.Theme.textColor, UI.Tokens.tintTrack)
                                    }
                                    Rectangle {
                                        width: Math.max(height, parent.width * categoryRow.ratio)
                                        height: parent.height
                                        radius: height / 2
                                        color: categoryRow.tint
                                    }
                                }
                                ChangeLabel {
                                    change: categoryRow.change
                                    font: Kirigami.Theme.smallFont
                                }
                            }
                        }
                    }
                }
            }

            QQC2.Label {
                Layout.fillWidth: true
                visible: spending.count === 0
                text: i18n("No expenses in this month.")
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                opacity: 0.7
            }
        }

        UI.Card {
            Layout.fillWidth: true
            visible: FinanceSummary.hasData
            title: i18n("Income and expenses")
            MonthInsights {
                Layout.fillWidth: true
                cashflow: cashflow
            }
            CashflowChart {
                Layout.fillWidth: true
                showLegend: false
                model: cashflow
            }
        }

        UI.Card {
            Layout.fillWidth: true
            visible: FinanceSummary.hasData && FinanceSummary.accountCount > 0
            title: i18n("Balance in accounts, last 90 days")
            BalanceChart {
                Layout.fillWidth: true
                Layout.preferredHeight: Kirigami.Units.gridUnit * 9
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

        SyncStatusLabel {
            Layout.fillWidth: true
            Layout.bottomMargin: Kirigami.Units.largeSpacing
        }
    }
}
