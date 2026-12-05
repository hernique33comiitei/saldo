// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

// A tappable row. `variant` (set once, when the row is created):
// - List: a list's delegate, edge to edge.
// - InCard: a row among a card's content (a bill, a link): its text in line
//   with the card's title and other content; only its background (the
//   pressed tint) reaches into the card's padding, by the row's own padding.
// Desktop: the style's ItemDelegate and its paddings. Phones: no background of
// its own (it sat as a white band on cards) and the design system's pressed
// tint instead of Breeze's highlight; a list row gets the page's side margins
// and room between rows, a row in a card 1.5 × largeSpacing all around its
// text, with the tint over the whole row, so it never sits tight on the text.
QQC2.ItemDelegate {
    id: row

    enum Variant {
        List,
        InCard
    }

    property int variant: ListRow.List

    Component.onCompleted: {
        if (Platform.isPhone) {
            background = phoneBackground.createObject(row);
            // Each side: the style sets them one by one, and those win over `padding`.
            if (variant === ListRow.InCard) {
                // The style insets the background 4 px inside the row: with it
                // the tint sat a few pixels from the text. The tint takes the
                // row's whole area, and the padding is all of the room around
                // the text. Less above and below than at the sides: rows one
                // after the other are apart by both, and with 1.5 ×
                // largeSpacing the overview's categories came out loose (#34).
                leftInset = 0;
                rightInset = 0;
                topInset = 0;
                bottomInset = 0;
                const room = Kirigami.Units.largeSpacing * 1.5;
                leftPadding = room;
                rightPadding = room;
                topPadding = Kirigami.Units.largeSpacing;
                bottomPadding = Kirigami.Units.largeSpacing;
            } else {
                leftPadding = Kirigami.Units.gridUnit;
                rightPadding = Kirigami.Units.gridUnit;
                topPadding = Kirigami.Units.largeSpacing;
                bottomPadding = Kirigami.Units.largeSpacing;
            }
        }
        // Text in line with the card's: only the background reaches into the
        // card's padding, by the row's own padding.
        if (variant === ListRow.InCard) {
            row.Layout.leftMargin = Qt.binding(() => -row.leftPadding);
            row.Layout.rightMargin = Qt.binding(() => -row.rightPadding);
        }
    }
    Component {
        id: phoneBackground
        Rectangle {
            radius: Tokens.radiusInner
            color: row.down || row.highlighted
                   ? Tokens.tint(Kirigami.Theme.backgroundColor, Kirigami.Theme.textColor, Tokens.tintPressed)
                   : "transparent"
        }
    }
}
