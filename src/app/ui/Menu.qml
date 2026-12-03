// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

// A popup menu. Desktop: the style's own. Phones: rounded, on the pages'
// surface color, and clear of the system bars.
QQC2.Menu {
    id: menu

    Component.onCompleted: {
        if (Platform.isPhone) {
            background = phoneBackground.createObject(menu.contentItem ? menu.contentItem.parent : null);
            // The window is drawn behind the status and navigation bars: a
            // long menu (the statement's categories) ended under the
            // navigation buttons. Qt shrinks it to fit and it scrolls.
            topMargin = Qt.binding(() => (QQC2.Overlay.overlay?.SafeArea?.margins.top ?? 0) + Kirigami.Units.smallSpacing);
            bottomMargin = Qt.binding(() => (QQC2.Overlay.overlay?.SafeArea?.margins.bottom ?? 0) + Kirigami.Units.smallSpacing);
        }
    }
    Component {
        id: phoneBackground
        Rectangle {
            implicitWidth: Kirigami.Units.gridUnit * 12
            radius: Tokens.radiusInner
            color: Kirigami.Theme.backgroundColor
            border.width: 1
            border.color: Tokens.tint(Kirigami.Theme.backgroundColor, Kirigami.Theme.textColor, Tokens.tintChip)
            Kirigami.Theme.colorSet: Kirigami.Theme.View
            Kirigami.Theme.inherit: false
        }
    }
}
