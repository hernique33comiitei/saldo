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
// bar, the bill on hover; a click emits billClicked() with the bill's row.
ColumnLayout {
    id: root

    property var model
    property real chartHeight: Kirigami.Units.gridUnit * 8

    signal billClicked(var bill)

    // Explicit range so the axis labels match the bars. Safe because the
    // model emits summaryChanged (maxValue) before it swaps the rows.
    readonly property var axis: ChartScale.zeroBased(model ? model.maxValue : 0, 3, 5)
    readonly property int count: model ? model.count : 0
    readonly property color closedColor: Kirigami.Theme.highlightColor
    readonly property color openColor: Kirigami.ColorUtils.tintWithAlpha(Kirigami.Theme.backgroundColor, Kirigami.Theme.highlightColor, 0.45)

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

    // Two fixed entries, not a Repeater over the colors: a model that changes
    // with the theme's colors rebuilt the entries while Kirigami was still
    // handing the new colors to them, and the app crashed.
    RowLayout {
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

        TextMetrics {
            id: widestValue
            font: Kirigami.Theme.smallFont
            text: root.axisText(root.axis.to)
        }

        // Grid lines and the value of each one.
        Repeater {
            model: root.axis.intervals + 1
            delegate: Item {
                id: tick
                required property int index
                readonly property real lineY: bars.y + bars.height * (1 - index / root.axis.intervals)

                Rectangle {
                    x: bars.x
                    y: tick.lineY
                    width: bars.width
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
            x: bars.x + hover.index * hover.columnWidth
            y: bars.y
            width: hover.columnWidth
            height: bars.height
            radius: Kirigami.Units.smallSpacing
            color: Kirigami.Theme.highlightColor
            opacity: 0.15
        }

        Charts.BarChart {
            id: bars
            anchors {
                left: parent.left
                leftMargin: widestValue.width + Kirigami.Units.smallSpacing
                right: parent.right
                top: parent.top
                topMargin: widestValue.height / 2
                bottom: months.top
                bottomMargin: Kirigami.Units.smallSpacing
            }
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

        // One label per bill, centered under its bar.
        Row {
            id: months
            anchors {
                left: bars.left
                right: bars.right
                bottom: parent.bottom
            }
            Repeater {
                model: root.model
                delegate: QQC2.Label {
                    required property string label
                    width: months.width / Math.max(1, root.count)
                    horizontalAlignment: Text.AlignHCenter
                    text: label
                    elide: Text.ElideRight
                    font: Kirigami.Theme.smallFont
                    opacity: 0.7
                }
            }
        }

        MouseArea {
            id: hover

            readonly property real columnWidth: bars.width / Math.max(1, root.count)
            readonly property int index: (containsMouse || pressed) && root.count > 0
                                         ? Math.max(0, Math.min(root.count - 1, Math.floor(mouseX / columnWidth))) : -1
            readonly property var row: index >= 0 && root.model ? root.model.get(index) : null

            anchors.fill: bars
            // Phones: no hover, so the tip shows only while pressed. With
            // hover, a finger that scrolled the page onto the chart left the
            // tip up after it lifted.
            hoverEnabled: !Kirigami.Settings.isMobile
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
