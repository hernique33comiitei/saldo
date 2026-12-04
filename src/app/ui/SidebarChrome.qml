// SPDX-License-Identifier: MIT
import QtQuick
import org.kde.kirigami as Kirigami

// Desktop: the sidebar's groups (an `expandible` action with children, such
// as Planning) read as groups. Kirigami titles a group like one of its pages,
// with the action's icon and a larger heading, so Planning read as a page and
// Recurring as another one after it. The title gets the phone drawer's
// caption look instead (no icon, small, semi-bold, dimmed), lined up with the
// pages' icons, and the group's pages are rows like any other (Kirigami
// indents them): the caption alone sets the group apart. Nothing on phones:
// their drawer is the app's own.
QtObject {
    id: chrome

    property Kirigami.GlobalDrawer drawer

    function restyle() {
        if (Platform.isPhone || !drawer) {
            return;
        }
        const groups = [];
        for (const action of drawer.actions) {
            if (action.expandible && action.children.length > 0) {
                groups.push(action);
            }
        }
        if (groups.length > 0) {
            restyleGroups(drawer.contentItem, groups);
        }
    }

    // A group's title is a Kirigami.Heading (it has a level) holding the
    // action's text, beside the action's icon, in a section header. The
    // header sits in the group's column, between the group's own row (hidden
    // while the group shows as a section; a row like any page's) and the rows
    // of its pages.
    function restyleGroups(item, groups) {
        if (!item) {
            return;
        }
        const group = item.level !== undefined ? groups.find(action => action.text === item.text) : undefined;
        if (group) {
            restyleGroup(item, group);
            return;
        }
        for (const child of item.children) {
            restyleGroups(child, groups);
        }
    }

    function restyleGroup(title, group) {
        const header = title.parent?.parent;
        const column = header?.parent?.parent;
        if (!header || header.topPadding === undefined || !column) {
            return;
        }
        const own = Array.from(column.children).find(child => child.tAction === group);
        if (title.objectName !== "saldoSidebarTitle") {
            title.objectName = "saldoSidebarTitle";
            title.font.pointSize = Kirigami.Theme.defaultFont.pointSize * Tokens.fontCaption;
            title.font.weight = Font.DemiBold;
            title.opacity = 0.7;
            for (const sibling of title.parent.children) {
                if (sibling !== title) {
                    sibling.visible = false;
                }
            }
            // Nearer its pages than the page above.
            header.topPadding = Kirigami.Units.largeSpacing * 2;
            header.bottomPadding = Kirigami.Units.smallSpacing;
            if (own) {
                header.leftPadding = Qt.binding(() => own.leftPadding);
            }
        }
        if (!own) {
            return;
        }
        // Every pass: the pages' rows come with the group's repeater.
        for (const child of column.children) {
            if (child !== own && child.tAction !== undefined && child.objectName !== "saldoSidebarPage") {
                child.objectName = "saldoSidebarPage";
                child.leftPadding = Qt.binding(() => own.leftPadding);
            }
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
