// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

// A hint inside a card: an icon, a short line in bold and a sentence under
// it, on a tonal panel (the overview's credit limit). Not a message about the
// app (that is a Banner): a reading of the numbers beside it. The same on
// both platforms; give it a width (the texts wrap) and, beside other content,
// `Layout.fillHeight` (the texts stay in the middle).
QQC2.Control {
    id: callout

    property string iconName
    property color iconColor: Kirigami.Theme.neutralTextColor
    property string title
    property string text

    padding: Kirigami.Units.largeSpacing * 1.5

    background: Rectangle {
        radius: Tokens.radiusInner
        color: Tokens.tint(Kirigami.Theme.backgroundColor, Kirigami.Theme.textColor, Tokens.tintSurface)
    }

    // Taller than its texts (beside other content), they sit in the middle.
    contentItem: Item {
        implicitWidth: row.implicitWidth
        implicitHeight: row.implicitHeight

        RowLayout {
            id: row
            anchors {
                left: parent.left
                right: parent.right
                verticalCenter: parent.verticalCenter
            }
            spacing: Kirigami.Units.largeSpacing

            Kirigami.Icon {
                Layout.alignment: Qt.AlignTop
                implicitWidth: Kirigami.Units.iconSizes.smallMedium
                implicitHeight: Kirigami.Units.iconSizes.smallMedium
                visible: callout.iconName.length > 0
                source: callout.iconName
                isMask: true
                color: callout.iconColor
            }
            ColumnLayout {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                spacing: Kirigami.Units.smallSpacing

                QQC2.Label {
                    Layout.fillWidth: true
                    visible: text.length > 0
                    text: callout.title
                    font.weight: Font.DemiBold
                    wrapMode: Text.Wrap
                }
                QQC2.Label {
                    Layout.fillWidth: true
                    visible: text.length > 0
                    text: callout.text
                    font: Kirigami.Theme.smallFont
                    wrapMode: Text.Wrap
                    opacity: 0.8
                }
            }
        }
    }
}
