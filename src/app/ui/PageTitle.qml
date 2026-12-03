// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

// A page's title on phones in the header, large and bold as current Android
// apps show it. Pages use it as their titleDelegate on phones only; sized like
// Kirigami's own DefaultPageTitleDelegate.
//
// The header's actions come first: the title takes the row's width minus the
// other items, counting the actions at their full width. Kirigami's actions
// row asks for no width of its own (preferred 0, minimum the ⋮ button), so a
// long title ("Mastercard Platinum") took the room and sent two icons to the
// overflow menu.
Item {
    id: title

    property alias text: heading.text

    // What the header's row leaves for the title. Its siblings in Kirigami's
    // header: the drawer and back buttons and the actions' row, which is
    // counted at its implicit width (all its actions), never at the width it
    // was given, so this does not feed back.
    readonly property real room: {
        const row = parent?.parent;
        if (!row || !row.children) {
            return implicitWidth;
        }
        let used = 0;
        let count = 0;
        for (let i = 0; i < row.children.length; ++i) {
            const item = row.children[i];
            if (item === parent || !item.visible) {
                continue;
            }
            used += item.maximumContentWidth !== undefined ? item.implicitWidth : item.width;
            ++count;
        }
        return row.width - used - (row.spacing ?? 0) * count;
    }

    Layout.fillWidth: true
    Layout.minimumWidth: 0
    Layout.preferredWidth: 0
    Layout.maximumWidth: Math.max(0, Math.min(implicitWidth, room))
    implicitWidth: Math.ceil(heading.implicitWidth)
    implicitHeight: Math.ceil(heading.implicitHeight)

    // Up to its maximum, the space left goes to the title before the actions'
    // row (which fills too). Set on the header's Loader, the item in the
    // layout: the Loader copies only fillWidth and the minimum, preferred and
    // maximum widths.
    Component.onCompleted: {
        if (parent) {
            parent.Layout.horizontalStretchFactor = 1000;
        }
    }

    Kirigami.Heading {
        id: heading
        anchors.fill: parent
        level: 1
        font.weight: Font.Bold
        maximumLineCount: 1
        elide: Text.ElideRight
        textFormat: Text.PlainText
        verticalAlignment: Text.AlignVCenter
    }
}
