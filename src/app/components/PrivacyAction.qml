// SPDX-License-Identifier: MIT
import QtQuick
import org.kde.kirigami as Kirigami
import org.saldo.core

// The eye in the pages' headers: hides or shows every amount
// (Config.privacyMode). Each page has its own copy, all with Ctrl+H: Qt hands
// a shortcut shared by several actions to one of them per press, and they all
// do the same.
Kirigami.Action {
    text: Config.privacyMode ? i18n("Show Values") : i18n("Hide Values")
    icon.name: Config.privacyMode ? "view-visible" : "view-hidden"
    // No shortcuts on phones: a menu showed them over the text ("Ctrl+H").
    shortcut: Kirigami.Settings.isMobile ? "" : "Ctrl+H"
    displayHint: Kirigami.Settings.isMobile ? Kirigami.DisplayHint.IconOnly : Kirigami.DisplayHint.KeepVisible
    onTriggered: Config.privacyMode = !Config.privacyMode
}
