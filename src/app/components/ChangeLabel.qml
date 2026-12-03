// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.saldo.core

// A spending change against the period before ("+12%"): red when it grew,
// green when it shrank. Empty without a `change` (nothing spent before).
QQC2.Label {
    id: label

    property var change: null
    readonly property bool hasChange: change !== null && change !== undefined

    visible: hasChange
    text: hasChange ? Money.signedPercent(change) : ""
    color: !hasChange ? Kirigami.Theme.disabledTextColor
         : change > 0.005 ? Kirigami.Theme.negativeTextColor
         : change < -0.005 ? Kirigami.Theme.positiveTextColor : Kirigami.Theme.disabledTextColor
    font.features: { "tnum": 1 }
}
