// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.saldo.ui as UI
import org.saldo.core

// A card bill, as a row of a card (UI.ListRow's InCard: text in line with the
// card's title). Two looks:
// - a list row: the title and the total on the first line; the subtitle (the
//   due date) and the change against the bill before ("+12%", red when it
//   grew: more spending) on the second, so the due date only shares its line
//   with the short change;
// - `headline`: the bill a card leads with, its total large on a line of its
//   own between the title and the subtitle.
// `chevron`: a way into the bill, at the right.
UI.ListRow {
    id: billRow

    property string title
    property string subtitle
    property real amount
    property string currency: "BRL"
    property var change: null
    property bool headline: false
    property bool chevron: false

    readonly property bool hasChange: change !== null && change !== undefined

    variant: UI.ListRow.InCard
    Layout.fillWidth: true

    contentItem: RowLayout {
        spacing: Kirigami.Units.largeSpacing

        ColumnLayout {
            Layout.fillWidth: true
            spacing: Kirigami.Units.smallSpacing

            RowLayout {
                Layout.fillWidth: true
                spacing: Kirigami.Units.largeSpacing
                QQC2.Label {
                    Layout.fillWidth: true
                    text: billRow.title
                    elide: Text.ElideRight
                    opacity: billRow.headline ? 0.8 : 1
                }
                MoneyLabel {
                    visible: !billRow.headline
                    value: billRow.amount
                    currency: billRow.currency
                }
            }
            MoneyLabel {
                Layout.fillWidth: true
                visible: billRow.headline
                value: billRow.amount
                currency: billRow.currency
                font.pointSize: Kirigami.Theme.defaultFont.pointSize * UI.Tokens.fontMoneyHeadline
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: Kirigami.Units.largeSpacing
                QQC2.Label {
                    Layout.fillWidth: true
                    text: billRow.subtitle
                    elide: Text.ElideRight
                    font: Kirigami.Theme.smallFont
                    opacity: 0.7
                }
                QQC2.Label {
                    visible: billRow.hasChange
                    text: billRow.hasChange ? Money.signedPercent(billRow.change) : ""
                    font: Kirigami.Theme.smallFont
                    color: !billRow.hasChange ? Kirigami.Theme.disabledTextColor
                         : billRow.change > 0.005 ? Kirigami.Theme.negativeTextColor
                         : billRow.change < -0.005 ? Kirigami.Theme.positiveTextColor : Kirigami.Theme.disabledTextColor
                }
            }
        }
        Kirigami.Icon {
            visible: billRow.chevron
            source: "go-next-symbolic"
            implicitWidth: Kirigami.Units.iconSizes.small
            implicitHeight: Kirigami.Units.iconSizes.small
        }
    }
}
