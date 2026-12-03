// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.saldo.core

// What the overview's month says beyond its totals: how much of the income
// was kept (or how much more went out), and, in the current month, where the
// expenses are heading at the pace so far.
ColumnLayout {
    id: insights

    required property CashflowModel cashflow

    readonly property bool hasRate: cashflow.endIncome > 0.005
    readonly property bool hasPace: cashflow.endPaceProjection > 0.005

    visible: hasRate || hasPace
    spacing: Kirigami.Units.smallSpacing

    QQC2.Label {
        Layout.fillWidth: true
        visible: insights.hasRate
        wrapMode: Text.Wrap
        font: Kirigami.Theme.smallFont
        opacity: 0.8
        text: insights.cashflow.endSavingsRate >= 0
              ? i18n("You kept %1 of the month's income.", Money.percent(insights.cashflow.endSavingsRate))
              : i18n("You spent %1 more than the month's income.", Money.percent(-insights.cashflow.endSavingsRate))
    }
    QQC2.Label {
        Layout.fillWidth: true
        visible: insights.hasPace
        wrapMode: Text.Wrap
        font: Kirigami.Theme.smallFont
        opacity: 0.8
        text: i18n("At this pace, %1 in expenses by %2.",
                   Config.privacyMode ? Money.masked : Money.format(insights.cashflow.endPaceProjection),
                   Money.shortDate(insights.cashflow.endPaceUntil))
    }
}
