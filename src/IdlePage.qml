import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

PrefPage {
        Label {
            text: qsTr("Stay awake stops the screensaver and the lock until idle is allowed again. To keep only the screensaver, set the lock to 0.")
            color: "#c8c8c8"
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            TextField {
                id: saver
                placeholderText: qsTr("Screensaver seconds")
                Material.theme: Material.Dark
                Material.accent: theme.accent
                Material.roundedScale: theme.radius
                Layout.fillWidth: true
                Layout.minimumWidth: 220
                enabled: backend.supported && !backend.busy
                validator: IntValidator { bottom: 1; top: 86400 }
                inputMethodHints: Qt.ImhDigitsOnly
                onTextEdited: backend.setIdleDraft(text, lock.text)
                onActiveFocusChanged: backend.setTyping(activeFocus)
            }
            TextField {
                id: lock
                placeholderText: qsTr("Lock seconds (0 = no lock)")
                Material.theme: Material.Dark
                Material.accent: theme.accent
                Material.roundedScale: theme.radius
                Layout.fillWidth: true
                Layout.minimumWidth: 220
                enabled: backend.supported && !backend.busy
                validator: IntValidator { bottom: 0; top: 86400 }
                inputMethodHints: Qt.ImhDigitsOnly
                onTextEdited: backend.setIdleDraft(saver.text, text)
                onActiveFocusChanged: backend.setTyping(activeFocus)
            }
            PrefButton {
                text: qsTr("Apply")
                onClicked: backend.setIdle(saver.text, lock.text)
            }
        }
        Label {
            text: qsTr("With the lock at 0, the screen is not locked. Anyone at the machine can use it.")
            color: "#c8c8c8"
            font.pixelSize: 12
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
        Label {
            text: qsTr("Display off turns only the screen off after this idle time. It starts no screensaver and does not lock. To use it alone, turn the screensaver off.")
            color: "#c8c8c8"
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            TextField {
                id: displayOff
                placeholderText: qsTr("Display off seconds (0 = off)")
                Material.theme: Material.Dark
                Material.accent: theme.accent
                Material.roundedScale: theme.radius
                Layout.fillWidth: true
                Layout.minimumWidth: 220
                enabled: backend.supported && !backend.busy
                validator: IntValidator { bottom: 0; top: 86400 }
                inputMethodHints: Qt.ImhDigitsOnly
                onActiveFocusChanged: backend.setTyping(activeFocus)
                onAccepted: backend.setChoice("displayOff", text)
            }
            PrefButton {
                text: qsTr("Apply")
                onClicked: backend.setChoice("displayOff", displayOff.text)
            }
        }
        SettingLine {
            title: qsTr("Stay awake")
            SwitchBox { setting: "stayAwake" }
        }
        SettingLine {
            title: qsTr("Screensaver")
            SwitchBox { setting: "screensaver" }
        }

    function showTimes() {
        if (!saver.activeFocus)
            saver.text = backend.value("idleScreensaver")
        if (!lock.activeFocus)
            lock.text = backend.value("idleLock")
        if (!displayOff.activeFocus)
            displayOff.text = backend.value("displayOff")
    }

    Component.onCompleted: showTimes()
    Connections {
        target: backend
        function onStampChanged() { showTimes() }
    }
}
