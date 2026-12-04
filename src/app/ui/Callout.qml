// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

// A hint inside a card: an icon, a short line in bold and a sentence under
// it, on a tonal panel, and optionally what goes with it under them (its
// children: a UI.Button). Not a message about the app (that is a Banner): a
// reading of the numbers beside it (the overview's credit limit). The same
// on both platforms; give it a width (the texts wrap) and, beside other
// content, `Layout.fillHeight`: the texts then sit in the middle, or at the
// top with the button at the bottom.
QQC2.Control {
    id: callout

    property string iconName
    property color iconColor: Kirigami.Theme.neutralTextColor
    property string title
    property string text
    default property alias content: extra.data

    // A card's own padding, so the texts and the button have clear room
    // above and below them. Each side: the KDE style sets them one by one,
    // and those win over `padding` (it changed nothing).
    leftPadding: Kirigami.Units.gridUnit
    rightPadding: Kirigami.Units.gridUnit
    topPadding: Kirigami.Units.gridUnit
    bottomPadding: Kirigami.Units.gridUnit

    background: Rectangle {
        radius: Tokens.radiusInner
        color: Tokens.tint(Kirigami.Theme.backgroundColor, Kirigami.Theme.textColor, Tokens.tintSurface)
    }

    contentItem: ColumnLayout {
        spacing: 0

        Item {
            Layout.fillHeight: true
            visible: extra.children.length === 0
        }
        RowLayout {
            Layout.fillWidth: true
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
        Item {
            Layout.fillHeight: true
        }
        ColumnLayout {
            id: extra
            Layout.fillWidth: true
            Layout.topMargin: Kirigami.Units.largeSpacing
            visible: children.length > 0
            spacing: Kirigami.Units.smallSpacing
        }
    }
}
