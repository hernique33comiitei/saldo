// SPDX-License-Identifier: MIT
pragma Singleton
import QtQuick
import org.kde.kirigami as Kirigami

// Design tokens of Saldo's design system (org.saldo.ui): every radius, tint,
// type size and brand color the components use, by role. Spacing stays
// Kirigami.Units (gridUnit, largeSpacing, smallSpacing); colors come from
// Kirigami.Theme, tinted with tint() by the amounts below.
QtObject {
    // Corner radii.
    readonly property real radiusCard: Kirigami.Units.gridUnit
    readonly property real radiusHero: Kirigami.Units.gridUnit * 1.25
    readonly property real radiusInner: Kirigami.Units.gridUnit * 0.75

    // How much of a color goes over the background (tint()).
    readonly property real tintBar: 0.05        // tab bar
    readonly property real tintSurface: 0.06    // cards
    readonly property real tintField: 0.08      // text fields (with a hairline: they also sit on cards)
    readonly property real tintChip: 0.12       // info chips, colored tiles, the open setup step
    readonly property real tintBadge: 0.18      // icon circles
    readonly property real tintSelected: 0.25   // a checked chip
    readonly property real tintActive: 0.28     // the current tab, the open drawer page
    readonly property real tintOutline: 0.25    // an unchecked chip's border
    readonly property real tintPressed: 0.1
    readonly property real tintTrack: 0.1       // the empty part of a bar
    readonly property real tintIconIdle: 0.75   // a tab's icon when not current
    readonly property real tintSwitchOff: 0.25  // a switch's track when off
    readonly property real tintScrim: 0.4       // the dark layer behind a sheet
    readonly property real tintInverse: 0.88    // a toast: the text color over the page, its text in the page's color
    // Bars of a chart, the highlight color over the background.
    readonly property real tintChartPending: 0.45     // a bar still growing (the open bill)
    readonly property real tintChartMuted: 0.5        // the bars behind an emphasized one
    readonly property real tintChartMutedPending: 0.3 // the same, still growing

    // A fixed-width font where Kirigami has none: Theme.fixedWidthFont is
    // newer than Debian 13's Kirigami 6.13 (use `fixedWidthFont?.family ??`).
    readonly property string monospaceFamily: "monospace"

    // Type scale, multipliers of the default font's point size.
    readonly property real fontMoneyLarge: 2.4
    readonly property real fontMoneyMedium: 1.3
    readonly property real fontMoneyHeadline: 1.5 // a card's headline amount (a bill's total)
    readonly property real fontTitle: 1.1
    readonly property real fontSection: 0.9
    readonly property real fontCaption: 0.85

    // Sizes.
    readonly property real touchTarget: Kirigami.Units.gridUnit * 2
    readonly property real chipHeight: Kirigami.Units.gridUnit * 2
    readonly property real drawerItemHeight: Kirigami.Units.gridUnit * 2.75
    readonly property real tabPillWidth: Kirigami.Units.gridUnit * 3.5
    readonly property real tabPillHeight: Kirigami.Units.gridUnit * 1.75
    readonly property real barThickness: Kirigami.Units.smallSpacing * 2.5
    readonly property real tabBarMaxWidth: Kirigami.Units.gridUnit * 30
    readonly property real heroPadding: Kirigami.Units.gridUnit * 1.25
    readonly property real fieldHeight: Kirigami.Units.gridUnit * 2.5
    readonly property real numberFieldWidth: Kirigami.Units.gridUnit * 11
    readonly property real buttonHeight: Kirigami.Units.gridUnit * 2.25
    readonly property real switchWidth: Kirigami.Units.gridUnit * 2.75
    readonly property real switchHeight: Kirigami.Units.gridUnit * 1.6
    readonly property real focusBorder: 2
    readonly property real sheetHandleWidth: Kirigami.Units.gridUnit * 2
    readonly property real sheetHandleHeight: 4
    readonly property real toastMinHeight: Kirigami.Units.gridUnit * 2.75
    readonly property real toastMaxWidth: Kirigami.Units.gridUnit * 30

    // How long a toast stays up, in ms: good news, then errors and hints.
    readonly property int toastShort: 4000
    readonly property int toastLong: 10000

    // The app icon's green, darkened for white text at 4.5:1 or more
    // (#17845a 4.7:1; the icon's own #1b9e6b gave 3.4:1). BalanceHero only.
    readonly property color brandStart: "#136b49"
    readonly property color brandEnd: "#17845a"

    // A color over a background, by one of the amounts above. (Font sizes:
    // Kirigami.Theme.defaultFont.pointSize * a scale above, in the item, since
    // Kirigami.Theme only attaches to items.)
    function tint(background: color, over: color, amount: real): color {
        return Kirigami.ColorUtils.tintWithAlpha(background, over, amount);
    }
}
