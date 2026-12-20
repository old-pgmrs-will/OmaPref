import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

PrefPage {
    property var ask: function(text, action, accept) {}

        SettingLine {
            title: qsTr("Power profile")
            ChoiceBox { setting: "power" }
        }
        SettingLine {
            title: qsTr("Suspend in the menu")
            SwitchBox { setting: "suspendMenu" }
        }
        Label {
            text: qsTr("Automatic sleep and hibernation change files in /etc, so a terminal opens. It asks for the administrator password when one is needed. Press Refresh after it says Done.")
            color: "#c8c8c8"
            font.pixelSize: 13
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
        SettingLine {
            title: qsTr("Automatic sleep")
            hint: qsTr("Current: %1").arg(backend.stamp >= 0 && backend.value("autoSleep") === "on" ? qsTr("On") : qsTr("Off"))
                  + "\n" + qsTr("Idle, the suspend key, the hibernate key and the lid can put the machine to sleep.")
            PrefButton {
                text: backend.stamp >= 0 && backend.value("autoSleep") === "on" ? qsTr("Turn off") : qsTr("Turn on")
                onClicked: {
                    const turningOn = backend.value("autoSleep") !== "on"
                    ask(turningOn
                        ? qsTr("Allow automatic sleep? The suspend key and the lid will suspend the machine again.")
                        : qsTr("Turn off automatic sleep? The machine then sleeps only from the menu or a command."),
                        function() { backend.setChoice("autoSleep", turningOn ? "on" : "off") },
                        turningOn ? qsTr("Turn on") : qsTr("Turn off"))
                }
            }
        }
        SettingLine {
            title: qsTr("Hibernation")
            hint: qsTr("Current: %1").arg(backend.stamp >= 0 && backend.value("hibernation") === "on" ? qsTr("On") : qsTr("Off"))
                  + "\n" + qsTr("Hibernate, suspend then hibernate, and hybrid sleep. Suspend stays allowed.")
            PrefButton {
                text: backend.stamp >= 0 && backend.value("hibernation") === "on" ? qsTr("Turn off") : qsTr("Turn on")
                onClicked: {
                    const turningOn = backend.value("hibernation") !== "on"
                    ask(turningOn
                        ? qsTr("Allow hibernation again?")
                        : qsTr("Turn off hibernation? Suspend stays allowed."),
                        function() { backend.setChoice("hibernation", turningOn ? "on" : "off") },
                        turningOn ? qsTr("Turn on") : qsTr("Turn off"))
                }
            }
        }
        SettingLine {
            title: qsTr("What starts sleep")
            Label {
                text: backend.stamp >= 0 ? backend.value("sleepTriggers") : ""
                color: "white"
                font.pixelSize: 16
            }
        }
        SettingLine {
            title: qsTr("What the system allows")
            Label {
                text: backend.stamp >= 0 ? backend.value("sleepAbilities") : ""
                color: "white"
                font.pixelSize: 16
            }
        }
}
