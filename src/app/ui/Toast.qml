// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

// A short message about something that just happened ("Pluggy data
// exported."). One per window, in Main.qml (`window: root`); pages call
// `applicationWindow().toast.show(text, UI.Toast.Positive)`, never Kirigami's
// showPassiveNotification. One at a time: a new one replaces the one shown.
// Desktop: Kirigami's passive notification, untouched, but closed by this
// component when its time is up: Kirigami's own timer only runs while the
// pointer is not over it, and after the export's save dialog it stayed up
// until clicked. Phones: a toast above the tabs, in the inverse of the page's
// colors (dark on light pages, light on dark ones), sliding up and fading in,
// closed by a tap or after its time.
QQC2.Popup {
    id: toast

    enum Kind {
        Information,
        Positive,
        Error
    }

    property Kirigami.ApplicationWindow window
    property string text
    property int kind: Toast.Information

    // Errors and hints stay up long enough to read; good news goes quickly.
    function show(message: string, kind: int) {
        toast.text = message;
        toast.kind = kind;
        hideTimer.interval = kind === Toast.Positive ? Tokens.toastShort : Tokens.toastLong;
        if (Platform.isPhone) {
            open();
        } else if (window) {
            if (hideTimer.running) {
                window.hidePassiveNotification(0);
            }
            window.showPassiveNotification(message, hideTimer.interval);
        }
        hideTimer.restart();
    }

    property Timer hideTimer: Timer {
        onTriggered: {
            if (Platform.isPhone) {
                toast.close();
            } else if (toast.window) {
                toast.window.hidePassiveNotification(0);
            }
        }
    }

    // Slides up into place as it shows.
    property real slide: 0

    // The window's content area: above the tabs on phones, so the toast
    // never covers them; clear of the gesture bar and the keyboard.
    parent: window ? window.contentItem : null
    modal: false
    focus: false
    closePolicy: QQC2.Popup.NoAutoClose
    margins: 0
    leftPadding: Kirigami.Units.gridUnit
    rightPadding: Kirigami.Units.gridUnit
    topPadding: Kirigami.Units.largeSpacing
    bottomPadding: Kirigami.Units.largeSpacing

    width: parent ? Math.min(parent.width - Kirigami.Units.gridUnit * 2, Tokens.toastMaxWidth) : 0
    implicitHeight: Math.max(Tokens.toastMinHeight, implicitContentHeight + topPadding + bottomPadding)
    x: parent ? Math.round((parent.width - width) / 2) : 0
    y: parent ? Math.min(parent.height - (parent.SafeArea?.margins.bottom ?? 0), Platform.keyboardTop(parent))
                - height - Kirigami.Units.largeSpacing + slide : 0

    enter: Transition {
        ParallelAnimation {
            NumberAnimation {
                property: "opacity"
                from: 0
                to: 1
                duration: Kirigami.Units.longDuration
                easing.type: Easing.OutCubic
            }
            NumberAnimation {
                property: "slide"
                from: Kirigami.Units.gridUnit
                to: 0
                duration: Kirigami.Units.longDuration
                easing.type: Easing.OutCubic
            }
        }
    }
    exit: Transition {
        NumberAnimation {
            property: "opacity"
            from: 1
            to: 0
            duration: Kirigami.Units.shortDuration
        }
    }

    background: Rectangle {
        Kirigami.Theme.inherit: false
        Kirigami.Theme.colorSet: Kirigami.Theme.View
        radius: Tokens.radiusInner
        color: Tokens.tint(Kirigami.Theme.backgroundColor, Kirigami.Theme.textColor, Tokens.tintInverse)
    }

    contentItem: RowLayout {
        id: content

        // Text in the page's own background color, over its inverse.
        readonly property color inverseText: Kirigami.Theme.backgroundColor

        Kirigami.Theme.inherit: false
        Kirigami.Theme.colorSet: Kirigami.Theme.View
        spacing: Kirigami.Units.largeSpacing
        Accessible.role: Accessible.AlertMessage
        Accessible.name: toast.text

        TapHandler {
            onTapped: toast.close()
        }

        Kirigami.Icon {
            visible: toast.kind !== Toast.Information
            source: toast.kind === Toast.Error ? "error-symbolic" : "checkmark"
            implicitWidth: Kirigami.Units.iconSizes.smallMedium
            implicitHeight: Kirigami.Units.iconSizes.smallMedium
            isMask: true
            color: content.inverseText
        }
        QQC2.Label {
            Layout.fillWidth: true
            text: toast.text
            color: content.inverseText
            wrapMode: Text.Wrap
            maximumLineCount: 3
            elide: Text.ElideRight
        }
    }
}
