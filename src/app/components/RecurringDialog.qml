// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.saldo.ui as UI
import org.saldo.core

// One recurrence: how often, when, its latest charges, the "active" switch
// (off: it ended) and the button that says it is not recurring (or undoes
// that).
UI.Sheet {
    id: dialog

    // RecurringModel the row came from, the row's key, and a copy of the row
    // (its roles). A copy: the list's delegate, and the row it hands over,
    // go away when the model reloads.
    property var recurring
    property string key
    property var item: ({})

    function openFor(model, row) {
        recurring = model;
        key = row.key;
        refresh();
        open();
    }

    // The row again after a change reloaded the model (the switch moved it
    // to another section, without the next date). Kept as it was when the
    // row left the list.
    function refresh() {
        for (let i = 0; i < recurring.count; ++i) {
            const row = recurring.get(i);
            if (row.key === key) {
                item = row;
                return;
            }
        }
    }

    Connections {
        target: dialog.visible ? dialog.recurring : null
        function onReloaded() {
            dialog.refresh();
        }
    }

    function amount(value) {
        return Config.privacyMode ? Money.masked : Money.format(value);
    }

    title: item.name ?? ""
    standardButtons: Kirigami.Dialog.Close
    // Our own button texts: Qt's come from the platform in the system's language.
    onAboutToShow: standardButton(Kirigami.Dialog.Close).text = i18n("Close")
    preferredWidth: Kirigami.Units.gridUnit * 24
    padding: Kirigami.Units.largeSpacing

    ColumnLayout {
        spacing: Kirigami.Units.largeSpacing

        MoneyLabel {
            Layout.alignment: Qt.AlignHCenter
            value: Math.abs(dialog.item.amount ?? 0)
            colored: dialog.item.income ?? false
            font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.6
            font.weight: Font.DemiBold
        }

        UI.FormLayout {
            Layout.fillWidth: true
            // Phones: the rows below.
            visible: !UI.Platform.isPhone

            QQC2.Label {
                Kirigami.FormData.label: i18n("How often:")
                text: dialog.item.rhythmLabel ?? ""
            }
            QQC2.Label {
                visible: (dialog.item.status ?? "") !== "stopped"
                Kirigami.FormData.label: (dialog.item.status ?? "") === "late" ? i18n("Expected on:") : i18n("Next on:")
                text: dialog.item.nextLabel ?? ""
            }
            QQC2.Label {
                Kirigami.FormData.label: i18n("Last on:")
                text: dialog.item.lastLabel ?? ""
            }
            QQC2.Label {
                visible: Math.abs((dialog.item.monthlyAmount ?? 0) - Math.abs(dialog.item.amount ?? 0)) > 0.005
                Kirigami.FormData.label: i18n("Per month:")
                text: dialog.amount(dialog.item.monthlyAmount ?? 0)
            }
        }

        // Phones: "label … value" rows as wide as the sheet (a FormLayout
        // centers its two columns, the labels aligned right).
        ColumnLayout {
            Layout.fillWidth: true
            visible: UI.Platform.isPhone
            spacing: Kirigami.Units.largeSpacing

            UI.InfoRow {
                label: i18nc("@label a recurring charge's detail", "How often")
                value: dialog.item.rhythmLabel ?? ""
            }
            UI.InfoRow {
                visible: (dialog.item.status ?? "") !== "stopped"
                label: (dialog.item.status ?? "") === "late" ? i18nc("@label a recurring charge's detail: the date it was due", "Expected on")
                                                             : i18nc("@label a recurring charge's detail", "Next on")
                value: dialog.item.nextLabel ?? ""
            }
            UI.InfoRow {
                label: i18nc("@label a recurring charge's detail", "Last on")
                value: dialog.item.lastLabel ?? ""
            }
            UI.InfoRow {
                visible: Math.abs((dialog.item.monthlyAmount ?? 0) - Math.abs(dialog.item.amount ?? 0)) > 0.005
                label: i18nc("@label a recurring charge's detail", "Per month")
                value: dialog.amount(dialog.item.monthlyAmount ?? 0)
            }
        }

        Kirigami.Separator {
            Layout.fillWidth: true
        }

        QQC2.Label {
            Layout.fillWidth: true
            text: i18n("Latest charges")
            font.weight: Font.DemiBold
        }
        Repeater {
            model: (dialog.item.charges ?? []).slice(0, 6)
            delegate: RowLayout {
                required property var modelData
                Layout.fillWidth: true
                spacing: Kirigami.Units.largeSpacing
                QQC2.Label {
                    Layout.fillWidth: true
                    text: modelData.dateLabel
                    elide: Text.ElideRight
                }
                MoneyLabel {
                    value: Math.abs(modelData.amount)
                }
            }
        }

        Kirigami.Separator {
            Layout.fillWidth: true
        }

        UI.Switch {
            Layout.fillWidth: true
            visible: !(dialog.item.hidden ?? false)
            text: i18nc("@option:check a recurring charge or income still going", "Active")
            checked: dialog.item.active ?? true
            onToggled: dialog.recurring.setActive(dialog.key, checked)
        }
        QQC2.Label {
            Layout.fillWidth: true
            Layout.maximumWidth: Kirigami.Units.gridUnit * 22
            visible: !(dialog.item.hidden ?? false)
            text: i18n("Counted in the totals while active. Switch it off when it has ended: it comes back by itself if it is charged again.")
            wrapMode: Text.Wrap
            font: Kirigami.Theme.smallFont
            opacity: 0.7
        }

        Kirigami.Separator {
            Layout.fillWidth: true
        }

        QQC2.Label {
            Layout.fillWidth: true
            Layout.maximumWidth: Kirigami.Units.gridUnit * 22
            text: (dialog.item.hidden ?? false)
                  ? i18n("You said this is not recurring: it is left out of the list and its totals.")
                  : i18n("Found because it came at a steady rhythm. If it never was a recurring charge, leave it out.")
            wrapMode: Text.Wrap
            font: Kirigami.Theme.smallFont
            opacity: 0.7
        }
        UI.Button {
            text: (dialog.item.hidden ?? false) ? i18n("Recurring After All") : i18n("Not Recurring")
            icon.name: (dialog.item.hidden ?? false) ? "edit-undo" : "view-hidden"
            onClicked: {
                dialog.recurring.setRecurring(dialog.key, dialog.item.hidden ?? false);
                dialog.close();
            }
        }
    }
}
