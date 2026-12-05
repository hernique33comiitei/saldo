// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

// "Label ........ value": one detail of something (a transaction's date,
// account, category), the label on the left and its value on the right. A
// value too long to fit beside the label wraps, aligned right, instead of
// pushing the row past the edge; a long label elides. The same on both
// platforms; the phones' detail sheets use it instead of a centered
// FormLayout.
RowLayout {
    id: row

    property alias label: labelText.text
    property alias value: valueText.text
    property alias valueColor: valueText.color

    Layout.fillWidth: true
    spacing: Kirigami.Units.largeSpacing

    // Both fill and shrink from their natural widths when the row is short
    // of room, each down to a minimum from its own text (never from the
    // row's width: a maximum bound to it made the layout rearrange itself
    // in a loop): a short value never wraps, a short label never elides.
    QQC2.Label {
        id: labelText
        Layout.fillWidth: true
        Layout.minimumWidth: Math.min(implicitWidth, Kirigami.Units.gridUnit * 5)
        Layout.alignment: Qt.AlignTop
        elide: Text.ElideRight
        opacity: 0.8
    }
    QQC2.Label {
        id: valueText
        Layout.fillWidth: true
        Layout.minimumWidth: Math.min(implicitWidth, Kirigami.Units.gridUnit * 8)
        Layout.alignment: Qt.AlignTop
        horizontalAlignment: Text.AlignRight
        wrapMode: Text.Wrap
        font.features: { "tnum": 1 }
    }
}
