// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.quickcharts as Charts

import "chartscale.js" as ChartScale

// A card's last closed bills and then the open one, oldest to newest. `model`
// is a BillChartModel. The open bill is lighter: it still grows until it
// closes. Value axis on the left, each bill's month (its due date) under its
// bar. With a mouse: the bill on hover, a click emits billClicked() with the
// bill's row. Phones (`interactive` false, `emphasizeLast`): just a picture,
// the newest bar (the open bill, which the page shows above the chart) solid
// among muted ones; the bill list under it already gives each month.
ColumnLayout {
    id: root

    property var model
    property real chartHeight: Kirigami.Units.gridUnit * 8
    property bool interactive: true
    property bool emphasizeLast: false
    // Share of its column each bar takes (BarChart centers each bar in its
    // column); 0: all of it but a largeSpacing gap. Phones show fewer bars,
    // which would otherwise grow wide.
    property real barShare: 0

    signal billClicked(var bill)

    // Explicit range so the axis labels match the bars. Safe because the
    // model emits summaryChanged (maxValue) before it swaps the rows.
    readonly property var axis: ChartScale.zeroBased(model ? model.maxValue : 0, 3, 5)
    readonly property int count: model ? model.count : 0
    readonly property color closedColor: Kirigami.Theme.highlightColor
    readonly property color openColor: Kirigami.ColorUtils.tintWithAlpha(Kirigami.Theme.backgroundColor, Kirigami.Theme.highlightColor, 0.45)
    // emphasizeLast: the other bars, muted (an open one more).
    readonly property color mutedClosedColor: Kirigami.ColorUtils.tintWithAlpha(Kirigami.Theme.backgroundColor, Kirigami.Theme.highlightColor, 0.5)
    readonly property color mutedOpenColor: Kirigami.ColorUtils.tintWithAlpha(Kirigami.Theme.backgroundColor, Kirigami.Theme.highlightColor, 0.3)

    // emphasizeLast: the bars as three stacked series (one value per row,
    // the others 0), so the newest bar gets a color of its own.
    property int revision: 0
    readonly property var series: {
        root.revision; // get() is not a binding: re-read after each reload
        const closed = [], open = [], newest = [];
        for (let i = 0; i < root.count; ++i) {
            const row = root.model.get(i);
            const isNewest = i === root.count - 1;
            closed.push(!isNewest && !row.isOpen ? row.total : 0);
            open.push(!isNewest && row.isOpen ? row.total : 0);
            newest.push(isNewest ? row.total : 0);
        }
        return { closed: closed, open: open, newest: newest };
    }
    Connections {
        target: root.model
        function onReloaded() {
            root.revision++;
        }
    }

    function axisText(value) {
        return Config.privacyMode ? Money.masked : Money.axisLabel(value, axis.step);
    }
    function amount(value) {
        return Config.privacyMode ? Money.masked : Money.format(value);
    }
    // "+12% vs. previous": empty when there is no previous bill to compare.
    function changeText(change) {
        if (change === undefined || change === null) {
            return "";
        }
        const signed = (change >= 0 ? "+" : "−") + Money.percent(Math.abs(change));
        return i18ndc("saldo", "bill compared with the one before; %1 signed percentage", "%1 vs. previous", signed);
    }

    spacing: Kirigami.Units.smallSpacing

    component LegendEntry: RowLayout {
        property alias text: name.text
        property alias color: dot.color
        spacing: Kirigami.Units.smallSpacing
        Rectangle {
            id: dot
            implicitWidth: Kirigami.Units.smallSpacing * 2
            implicitHeight: implicitWidth
            radius: width / 2
        }
        QQC2.Label {
            id: name
            font: Kirigami.Theme.smallFont
        }
    }

    // The legend (emphasizeLast: the page names the newest bar instead).
    // Two fixed entries, not a Repeater over the colors: a model that changes
    // with the theme's colors rebuilt the entries while Kirigami was still
    // handing the new colors to them, and the app crashed.
    RowLayout {
        visible: !root.emphasizeLast
        spacing: Kirigami.Units.largeSpacing
        LegendEntry {
            text: i18nd("saldo", "Closed bills")
            color: root.closedColor
        }
        LegendEntry {
            text: i18nd("saldo", "Open bill")
            color: root.openColor
        }
    }

    Item {
        id: plot

        Layout.fillWidth: true
        Layout.preferredHeight: root.chartHeight

        // The axis labels' own font, from a label: Kirigami.Theme on a
        // TextMetrics (not an item) gave Android's default font, narrower
        // than the labels', and the values spilled into the card's padding.
        QQC2.Label {
            id: axisFont
            visible: false
            font: Kirigami.Theme.smallFont
        }
        TextMetrics {
            id: widestValue
            font: axisFont.font
            text: root.axisText(root.axis.to)
        }

        // One column per bill: grid lines, months, hover and taps go by it.
        Item {
            id: columns
            anchors {
                left: parent.left
                leftMargin: widestValue.width + Kirigami.Units.smallSpacing
                right: parent.right
                top: parent.top
                topMargin: widestValue.height / 2
                bottom: months.top
                bottomMargin: Kirigami.Units.smallSpacing
            }
            // With barShare: the gap between bars (BarChart splits it around each bar).
            readonly property real gap: root.barShare > 0 ? width / Math.max(1, root.count) * (1 - root.barShare) : Kirigami.Units.largeSpacing
        }

        // Grid lines and the value of each one.
        Repeater {
            model: root.axis.intervals + 1
            delegate: Item {
                id: tick
                required property int index
                readonly property real lineY: columns.y + columns.height * (1 - index / root.axis.intervals)

                Rectangle {
                    x: columns.x
                    y: tick.lineY
                    width: columns.width
                    height: 1
                    color: Kirigami.ColorUtils.linearInterpolation(Kirigami.Theme.backgroundColor, Kirigami.Theme.textColor, 0.12)
                }
                QQC2.Label {
                    width: widestValue.width
                    y: tick.lineY - height / 2
                    horizontalAlignment: Text.AlignRight
                    text: root.axisText(root.axis.from + tick.index * root.axis.step)
                    font: Kirigami.Theme.smallFont
                    opacity: 0.7
                }
            }
        }

        // Hovered bill.
        Rectangle {
            visible: hover.index >= 0
            x: columns.x + hover.index * hover.columnWidth
            y: columns.y
            width: hover.columnWidth
            height: columns.height
            radius: Kirigami.Units.smallSpacing
            color: Kirigami.Theme.highlightColor
            opacity: 0.15
        }

        Charts.BarChart {
            id: bars
            visible: !root.emphasizeLast
            anchors.fill: columns
            // One of the two is 0 in every row: stacked, each bar shows the other.
            valueSources: [
                Charts.ModelSource { model: root.model; roleName: "closed" },
                Charts.ModelSource { model: root.model; roleName: "open" }
            ]
            colorSource: Charts.ArraySource { array: [root.closedColor, root.openColor] }
            nameSource: Charts.ArraySource { array: [i18nd("saldo", "Closed bills"), i18nd("saldo", "Open bill")] }
            stacked: true
            yRange.from: root.axis.from
            yRange.to: root.axis.to
            yRange.automatic: false
            spacing: Kirigami.Units.largeSpacing
            radius: 2
        }
        // emphasizeLast: closed, open and the newest, one of the three in every row.
        Charts.BarChart {
            visible: root.emphasizeLast
            anchors.fill: columns
            valueSources: [
                Charts.ArraySource { array: root.series.closed },
                Charts.ArraySource { array: root.series.open },
                Charts.ArraySource { array: root.series.newest }
            ]
            colorSource: Charts.ArraySource { array: [root.mutedClosedColor, root.mutedOpenColor, root.closedColor] }
            nameSource: Charts.ArraySource { array: [i18nd("saldo", "Closed bills"), i18nd("saldo", "Open bill"), i18nd("saldo", "Latest bill")] }
            stacked: true
            yRange.from: root.axis.from
            yRange.to: root.axis.to
            yRange.automatic: false
            spacing: columns.gap
            radius: 2
        }

        // One label per bill, centered under its bar.
        Row {
            id: months
            anchors {
                left: columns.left
                right: columns.right
                bottom: parent.bottom
            }
            Repeater {
                model: root.model
                delegate: QQC2.Label {
                    required property string label
                    required property int index
                    readonly property bool newest: root.emphasizeLast && index === root.count - 1
                    width: months.width / Math.max(1, root.count)
                    horizontalAlignment: Text.AlignHCenter
                    text: label
                    elide: Text.ElideRight
                    font: Kirigami.Theme.smallFont
                    color: newest ? Kirigami.Theme.highlightColor : Kirigami.Theme.textColor
                    opacity: newest ? 1 : 0.7
                }
            }
        }

        MouseArea {
            id: hover

            readonly property real columnWidth: columns.width / Math.max(1, root.count)
            readonly property int index: (containsMouse || pressed) && root.count > 0
                                         ? Math.max(0, Math.min(root.count - 1, Math.floor(mouseX / columnWidth))) : -1
            readonly property var row: index >= 0 && root.model ? root.model.get(index) : null

            anchors.fill: columns
            enabled: root.interactive
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: mouse => {
                const column = Math.floor(mouse.x / columnWidth);
                if (root.model && column >= 0 && column < root.count) {
                    root.billClicked(root.model.get(column));
                }
            }

            // Own lines instead of `text`, and an explicit content size (see
            // CashflowChart: the Breeze style measured the first line only).
            QQC2.ToolTip {
                visible: hover.row !== null
                x: Math.max(0, Math.min(hover.width - width, (hover.index + 0.5) * hover.columnWidth - width / 2))
                y: -height - Kirigami.Units.smallSpacing
                contentWidth: tipLines.implicitWidth
                contentHeight: tipLines.implicitHeight
                contentItem: ColumnLayout {
                    id: tipLines
                    spacing: 0
                    QQC2.Label {
                        text: hover.row ? (hover.row.isOpen ? i18nd("saldo", "Open bill, due %1", hover.row.dueLabel)
                                                            : i18nd("saldo", "Bill due %1", hover.row.dueLabel)) : ""
                        font.weight: Font.DemiBold
                    }
                    QQC2.Label {
                        text: hover.row ? root.amount(hover.row.total) : ""
                    }
                    QQC2.Label {
                        visible: text.length > 0
                        text: hover.row ? root.changeText(hover.row.change) : ""
                        opacity: 0.8
                    }
                }
            }
        }
    }
}
