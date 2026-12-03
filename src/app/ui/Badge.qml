// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

// A few characters in a tinted pill, next to a row's text: a purchase's
// installment ("3/10"). Not tappable. The same on the desktop and on phones
// (KDE has no control of its own for it). `accessibleName` says what the
// short text means ("installment 3/10").
Rectangle {
    id: badge

    property alias text: label.text
    property string accessibleName: text
    property color tint: Kirigami.Theme.textColor

    implicitWidth: label.implicitWidth + Kirigami.Units.smallSpacing * 3
    // In a row, the text beside it elides first.
    Layout.minimumWidth: implicitWidth
    implicitHeight: label.implicitHeight + Kirigami.Units.smallSpacing
    radius: height / 2
    color: Tokens.tint(Kirigami.Theme.backgroundColor, tint, Tokens.tintChip)

    Accessible.role: Accessible.StaticText
    Accessible.name: accessibleName

    QQC2.Label {
        id: label
        anchors.centerIn: parent
        font.pointSize: Kirigami.Theme.defaultFont.pointSize * Tokens.fontCaption
        font.features: { "tnum": 1 }
        Accessible.ignored: true
    }
}
