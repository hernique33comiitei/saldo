// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.saldo.ui as UI
import org.saldo.core

// Subscriptions, bills and income that repeat, found in the transactions
// (RecurringModel): what they cost a month and a year, recent price
// increases, then each one with its rhythm and next date. A row opens its
// charges and "This is not recurring".
RefreshablePage {
    id: page

    readonly property bool phone: Kirigami.Settings.isMobile

    title: i18n("Recurring")

    actions: [
        Kirigami.Action {
            text: i18n("Refresh")
            icon.name: "view-refresh"
            shortcut: Kirigami.Settings.isMobile ? "" : StandardKey.Refresh
            displayHint: page.phone ? Kirigami.DisplayHint.IconOnly : Kirigami.DisplayHint.NoPreference
            enabled: Credentials.configured && !SyncManager.running
            onTriggered: SyncManager.sync()
        },
        PrivacyAction {},
        Kirigami.Action {
            text: i18n("Show Not Recurring")
            icon.name: "view-hidden"
            checkable: true
            checked: recurring.showHidden
            visible: recurring.hiddenCount > 0 || recurring.showHidden
            displayHint: Kirigami.DisplayHint.AlwaysHide
            onTriggered: recurring.showHidden = checked
        }
    ]

    // The totals, then recent price increases. Not in the list's header: a
    // header that grows after the list has laid out is left scrolled out of
    // view (it never showed on phones).
    header: ColumnLayout {
        spacing: 0

        UI.SummaryHeader {
            Layout.fillWidth: true
            visible: recurring.expenseCount > 0 || recurring.monthlyIncome > 0
            SummaryRow {
                Layout.fillWidth: true
                iconName: "media-playlist-repeat"
                label: i18n("Expenses per month")
                value: recurring.monthlyExpenses
                emphasized: true
            }
            SummaryRow {
                Layout.fillWidth: true
                label: i18n("Per year")
                value: recurring.yearlyExpenses
            }
            SummaryRow {
                Layout.fillWidth: true
                visible: recurring.monthlyIncome > 0
                label: i18n("Income per month")
                value: recurring.monthlyIncome
            }
        }

        Repeater {
            model: recurring.increases
            delegate: UI.Banner {
                required property var modelData
                Layout.fillWidth: true
                Layout.leftMargin: page.phone ? Kirigami.Units.gridUnit : 0
                Layout.rightMargin: page.phone ? Kirigami.Units.gridUnit : 0
                Layout.bottomMargin: page.phone ? Kirigami.Units.largeSpacing : 0
                position: page.phone ? Kirigami.InlineMessage.Inline : Kirigami.InlineMessage.Header
                type: Kirigami.MessageType.Warning
                visible: true
                text: i18nc("@info a recurring charge's price went up: name, old amount, new amount, change",
                            "%1 went up from %2 to %3 (%4)",
                            modelData.name,
                            Config.privacyMode ? Money.masked : Money.format(modelData.previousAmount),
                            Config.privacyMode ? Money.masked : Money.format(modelData.amount),
                            Money.signedPercent(modelData.change))
            }
        }
    }

    ListView {
        id: list

        model: RecurringModel {
            id: recurring
        }

        section.property: "section"
        section.delegate: UI.SectionHeader {}

        delegate: UI.ListRow {
            id: delegate
            required property var model

            width: ListView.view.width
            onClicked: details.openFor(recurring, delegate.model)

            contentItem: RowLayout {
                spacing: Kirigami.Units.largeSpacing
                opacity: delegate.model.status === "stopped" || delegate.model.hidden ? 0.6 : 1

                Kirigami.Icon {
                    visible: !page.phone
                    source: delegate.model.iconName
                    implicitWidth: Kirigami.Units.iconSizes.medium
                    implicitHeight: Kirigami.Units.iconSizes.medium
                }
                UI.IconBadge {
                    visible: page.phone
                    source: delegate.model.iconName
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0
                    QQC2.Label {
                        Layout.fillWidth: true
                        text: delegate.model.name
                        font.weight: page.phone ? Font.DemiBold : Font.Normal
                        elide: Text.ElideRight
                    }
                    QQC2.Label {
                        Layout.fillWidth: true
                        text: delegate.model.status === "stopped"
                              ? i18nc("@info rhythm · date", "%1 · last %2", delegate.model.rhythmLabel, delegate.model.lastShort)
                              : delegate.model.status === "late"
                                ? i18nc("@info rhythm · date", "%1 · expected %2", delegate.model.rhythmLabel, delegate.model.nextShort)
                                : i18nc("@info rhythm · date", "%1 · next %2", delegate.model.rhythmLabel, delegate.model.nextShort)
                        wrapMode: Text.Wrap
                        font: Kirigami.Theme.smallFont
                        opacity: 0.7
                    }
                }
                ColumnLayout {
                    spacing: 0
                    MoneyLabel {
                        Layout.alignment: Qt.AlignRight
                        value: Math.abs(delegate.model.amount)
                        colored: delegate.model.income
                        font.weight: page.phone ? Font.DemiBold : Font.Normal
                    }
                    ChangeLabel {
                        Layout.alignment: Qt.AlignRight
                        change: delegate.model.change
                        font: Kirigami.Theme.smallFont
                    }
                    UI.Badge {
                        Layout.alignment: Qt.AlignRight
                        visible: delegate.model.status === "late" && !delegate.model.hidden
                        text: i18nc("@info a recurring charge did not come when expected", "Late")
                        tint: Kirigami.Theme.neutralTextColor
                    }
                }
            }
        }

        UI.EmptyState {
            anchors.centerIn: parent
            width: parent.width - Kirigami.Units.gridUnit * 4
            visible: list.count === 0
            icon.name: "media-playlist-repeat"
            text: i18n("No recurring charges found")
            explanation: i18n("Subscriptions, bills and income that repeat appear here after they have come a few times.")
        }
    }

    RecurringDialog {
        id: details
    }
}
