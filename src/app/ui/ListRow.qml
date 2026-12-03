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
// and room between rows, a row in a card a largeSpacing all around its text,
// so the pressed tint never sits tight on it.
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
            const side = variant === ListRow.InCard ? Kirigami.Units.largeSpacing : Kirigami.Units.gridUnit;
            leftPadding = side;
            rightPadding = side;
            topPadding = Kirigami.Units.largeSpacing;
            bottomPadding = Kirigami.Units.largeSpacing;
        }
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
