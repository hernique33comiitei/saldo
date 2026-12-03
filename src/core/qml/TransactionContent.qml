// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

// Content of one transaction row (used inside the app and widget delegates).
RowLayout {
    id: content

    property string description
    property string categoryLabel
    property string categoryIcon: "tag-symbolic"
    property string accountName
    property string installment
    property real amount: 0
    property string currency: "BRL"
    property bool pending: false
    // Movement between the user's own accounts: shown, but not counted.
    property bool internal: false
    property bool showAccount: true
    // The installment ("3/10") as a badge right after the description, instead
    // of in the line under it. Its root takes `text` and `accessibleName`: the
    // app passes the design system's UI.Badge, the widget one in Plasma's look.
    property Component installmentBadge: null

    readonly property bool badgeShown: installmentBadge !== null && installment.length > 0

    spacing: Kirigami.Units.largeSpacing

    Kirigami.Icon {
        source: content.internal ? "exchange-positions" : content.categoryIcon
        implicitWidth: Kirigami.Units.iconSizes.smallMedium
        implicitHeight: Kirigami.Units.iconSizes.smallMedium
        Layout.alignment: Qt.AlignVCenter
    }

    ColumnLayout {
        Layout.fillWidth: true
        spacing: 0

        // The badge follows the description's text, and the description
        // gives up room (elides) before the badge does. The description takes
        // the free room before the filler (stretch factors), up to its text's
        // width rounded up (rounded down, a fraction of a pixel short, it
        // elided with room to spare); preferred 0 so a long one does not
        // widen whatever holds the row.
        RowLayout {
            Layout.fillWidth: true
            spacing: Kirigami.Units.smallSpacing
            QQC2.Label {
                Layout.fillWidth: true
                Layout.preferredWidth: 0
                Layout.maximumWidth: Math.ceil(implicitWidth)
                Layout.horizontalStretchFactor: 1000
                text: content.description
                elide: Text.ElideRight
                maximumLineCount: 1
            }
            Loader {
                Layout.alignment: Qt.AlignVCenter
                Layout.minimumWidth: implicitWidth
                active: content.badgeShown
                sourceComponent: content.installmentBadge
                onLoaded: {
                    item.text = Qt.binding(() => content.installment);
                    item.accessibleName = Qt.binding(() => i18nd("saldo", "installment %1", content.installment));
                }
            }
            Item {
                Layout.fillWidth: true
                Layout.horizontalStretchFactor: 1
            }
        }
        QQC2.Label {
            Layout.fillWidth: true
            text: [
                content.internal ? i18nd("saldo", "Between your accounts") : content.categoryLabel,
                content.showAccount ? content.accountName : "",
                content.installment.length > 0 && !content.badgeShown ? i18nd("saldo", "installment %1", content.installment) : "",
                content.pending ? i18nd("saldo", "pending") : ""
            ].filter(part => part.length > 0).join(" · ")
            elide: Text.ElideRight
            maximumLineCount: 1
            font: Kirigami.Theme.smallFont
            opacity: 0.7
        }
    }

    MoneyLabel {
        Layout.alignment: Qt.AlignVCenter
        value: content.amount
        currency: content.currency
        signed: true
        colored: !content.internal
        opacity: content.internal ? 0.55 : content.pending ? 0.7 : 1
    }
}
