// SPDX-License-Identifier: MIT
import QtQuick
import org.kde.kirigami as Kirigami

// A dialog. Desktop: Kirigami's, centered. Phones: a bottom sheet
// (SheetStyle), its content in line with the title, at the pages' side
// margin (gridUnit) whatever padding the dialog sets for the desktop: with
// the dialogs' largeSpacing, the switches and texts sat closer to the edge
// than the title. (Not in SheetStyle: ConfirmSheet pads its own content.)
Kirigami.Dialog {
    id: dialog

    readonly property SheetStyle sheetStyle: SheetStyle {
        sheet: dialog
    }

    Component.onCompleted: {
        sheetStyle.apply();
        if (Platform.isPhone) {
            // Each side: those win over `padding`.
            leftPadding = Kirigami.Units.gridUnit;
            rightPadding = Kirigami.Units.gridUnit;
        }
    }
}
