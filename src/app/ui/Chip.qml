// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

// A filter chip (phones). `checked` only shows the state (the user of the chip
// sets it), so a binding to it is never broken by a click. `dropDown` shows an
// arrow instead of the check mark (the chip opens a menu). `removable` shows a
// ✕ instead, for a filter that is on and named by the chip's text ("Groceries"):
// the ✕ emits removed(), the rest of the chip still clicked().
QQC2.AbstractButton {
    id: chip

    property bool dropDown: false
    property bool removable: false

    signal removed()

    implicitWidth: row.implicitWidth + Kirigami.Units.largeSpacing * 3
    implicitHeight: Math.max(row.implicitHeight + Kirigami.Units.smallSpacing * 2, Tokens.chipHeight)
    Accessible.role: chip.dropDown ? Accessible.ButtonMenu : Accessible.CheckBox
    Accessible.checkable: !chip.dropDown
    Accessible.checked: chip.checked

    background: Rectangle {
        radius: height / 2
        color: chip.checked ? Tokens.tint(Kirigami.Theme.backgroundColor, Kirigami.Theme.highlightColor, Tokens.tintSelected)
             : chip.down ? Tokens.tint(Kirigami.Theme.backgroundColor, Kirigami.Theme.textColor, Tokens.tintPressed)
             : "transparent"
        border.width: chip.checked ? 0 : 1
        border.color: Tokens.tint(Kirigami.Theme.backgroundColor, Kirigami.Theme.textColor, Tokens.tintOutline)
    }

    contentItem: Item {
        RowLayout {
            id: row
            anchors.centerIn: parent
            spacing: Kirigami.Units.smallSpacing

            Kirigami.Icon {
                visible: chip.checked && !chip.dropDown && !chip.removable
                source: "checkmark"
                implicitWidth: Kirigami.Units.iconSizes.small
                implicitHeight: Kirigami.Units.iconSizes.small
                isMask: true
                color: Kirigami.Theme.textColor
            }
            QQC2.Label {
                text: chip.text
                font.weight: chip.checked ? Font.DemiBold : Font.Normal
            }
            Kirigami.Icon {
                visible: chip.dropDown
                source: "arrow-down"
                implicitWidth: Kirigami.Units.iconSizes.small
                implicitHeight: Kirigami.Units.iconSizes.small
                isMask: true
                color: Kirigami.Theme.textColor
            }
            // A button of its own: it takes the press, so the chip does not
            // also click.
            QQC2.AbstractButton {
                visible: chip.removable
                implicitWidth: Kirigami.Units.iconSizes.small + Kirigami.Units.smallSpacing * 2
                implicitHeight: implicitWidth
                Accessible.name: i18nc("@action:button remove a filter; %1 what it filters by", "Remove %1", chip.text)
                onClicked: chip.removed()
                background: Rectangle {
                    radius: height / 2
                    color: parent.down ? Tokens.tint(Kirigami.Theme.backgroundColor, Kirigami.Theme.textColor, Tokens.tintPressed) : "transparent"
                }
                contentItem: Kirigami.Icon {
                    source: "window-close-symbolic"
                    implicitWidth: Kirigami.Units.iconSizes.small
                    implicitHeight: Kirigami.Units.iconSizes.small
                    isMask: true
                    color: Kirigami.Theme.textColor
                }
                padding: Kirigami.Units.smallSpacing
            }
        }
    }
}
