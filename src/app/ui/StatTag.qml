// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

// A total in a tinted pill: a label and its value, the value in the tint's
// color (income positive, expenses negative; the text color for a plain
// count). A list's totals under its filters (the statement), side by side in
// a Flow, which wraps them on narrow widths. Not tappable. The same on the
// desktop and on phones (KDE has no control of its own for it).
Rectangle {
    id: tag

    property string label
    property string value
    property color tint: Kirigami.Theme.textColor

    implicitWidth: row.implicitWidth + Kirigami.Units.largeSpacing * 2
    implicitHeight: row.implicitHeight + Kirigami.Units.smallSpacing * 2
    radius: height / 2
    color: Tokens.tint(Kirigami.Theme.backgroundColor, tint, Tokens.tintChip)

    Accessible.role: Accessible.StaticText
    Accessible.name: label.length > 0 ? label + " " + value : value

    RowLayout {
        id: row
        anchors.centerIn: parent
        spacing: Kirigami.Units.smallSpacing

        QQC2.Label {
            visible: tag.label.length > 0
            text: tag.label
            opacity: 0.8
            Accessible.ignored: true
        }
        QQC2.Label {
            text: tag.value
            color: tag.tint
            font.weight: Font.DemiBold
            font.features: { "tnum": 1 }
            Accessible.ignored: true
        }
    }
}
