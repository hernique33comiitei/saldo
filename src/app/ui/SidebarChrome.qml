// SPDX-License-Identifier: MIT
import QtQuick
import org.kde.kirigami as Kirigami

// Desktop: the sidebar's groups (an `expandible` action with children, such
// as Planning) read as groups. Kirigami titles a group like one of its pages,
// with the action's icon and a larger heading, so Planning read as a page and
// Recurring as another one after it. The title gets the phone drawer's
// caption look instead (no icon, small, semi-bold, dimmed) over the group's
// pages, which Kirigami already indents. Nothing on phones: their drawer is
// the app's own.
QtObject {
    id: chrome

    property Kirigami.GlobalDrawer drawer

    function restyle() {
        if (Platform.isPhone || !drawer) {
            return;
        }
        const titles = [];
        for (const action of drawer.actions) {
            if (action.expandible && action.children.length > 0) {
                titles.push(action.text);
            }
        }
        if (titles.length > 0) {
            restyleTitles(drawer.contentItem, titles);
        }
    }

    // A group's title is a Kirigami.Heading (it has a level) holding the
    // action's text, beside the action's icon.
    function restyleTitles(item, titles) {
        if (!item) {
            return;
        }
        if (item.level !== undefined && titles.includes(item.text)) {
            if (item.objectName !== "saldoSidebarTitle") {
                item.objectName = "saldoSidebarTitle";
                item.font.pointSize = Kirigami.Theme.defaultFont.pointSize * Tokens.fontCaption;
                item.font.weight = Font.DemiBold;
                item.opacity = 0.7;
                for (const sibling of item.parent.children) {
                    if (sibling !== item) {
                        sibling.visible = false;
                    }
                }
                // Nearer its pages than the page above (the section header
                // holds the row that holds the title).
                const header = item.parent.parent;
                if (header && header.topPadding !== undefined) {
                    header.topPadding = Kirigami.Units.largeSpacing * 2;
                    header.bottomPadding = Kirigami.Units.smallSpacing;
                }
            }
            return;
        }
        for (const child of item.children) {
            restyleTitles(child, titles);
        }
    }

    Component.onCompleted: restyle()

    // And a few passes after: the drawer may build its rows later.
    property Timer passes: Timer {
        property int left: 4
        interval: 150
        repeat: true
        running: !Platform.isPhone
        onTriggered: {
            chrome.restyle();
            if (--left <= 0) {
                stop();
            }
        }
    }
}
