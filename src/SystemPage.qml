import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

PrefPage {
    property var ask: function(text, action) {}

        SettingLine {
            title: qsTr("Language")
            ChoiceBox { setting: "language" }
        }
        SettingLine {
            title: qsTr("Session locale")
            Label {
                text: backend.stamp >= 0 ? backend.value("sessionLocale") : ""
                color: "white"
                font.pixelSize: 16
            }
        }
        SettingLine {
            title: qsTr("System locale")
            Label {
                text: backend.stamp >= 0 ? backend.value("systemLocale") : ""
                color: "white"
                font.pixelSize: 16
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 8
            Label {
                text: qsTr("DNS")
                color: "white"
                font.pixelSize: 16
            }
            Label {
                text: qsTr("Current: %1").arg(backend.stamp >= 0 ? backend.value("dns") : "")
                color: "#c8c8c8"
                font.pixelSize: 13
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Label {
                text: qsTr("DNS opens a terminal because it needs an administrator password.")
                color: "#c8c8c8"
                font.pixelSize: 13
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Flow {
                Layout.fillWidth: true
                width: parent.width
                spacing: 8
                PrefButton { text: "Cloudflare"; onClicked: backend.setChoice("dns", "Cloudflare") }
                PrefButton { text: "Google"; onClicked: backend.setChoice("dns", "Google") }
                PrefButton { text: "DHCP"; onClicked: backend.setChoice("dns", "DHCP") }
                PrefButton {
                    accented: false
                    text: qsTr("Custom DNS")
                    onClicked: backend.setChoice("dns.custom", "open")
                }
            }
        }
        SettingLine {
            title: qsTr("Bluetooth")
            visible: backend.stamp >= 0 && backend.present("bluetooth")
            SwitchBox { setting: "bluetooth" }
        }
        SettingLine {
            title: qsTr("Silence notifications")
            SwitchBox { setting: "notifications" }
        }
        SettingLine {
            title: qsTr("Crash notifications")
            SwitchBox { setting: "crashCapture" }
        }
        SettingLine {
            title: qsTr("Full screen desktop")
            hint: backend.stamp >= 0 && backend.value("fullscreen") === "on" ? qsTr("On") : qsTr("Off")
            PrefButton {
                text: backend.stamp >= 0 && backend.value("fullscreen") === "on" ? qsTr("Turn off") : qsTr("Turn on")
                onClicked: {
                    const turningOn = backend.value("fullscreen") !== "on"
                    ask(turningOn
                        ? qsTr("Turn on a full screen desktop? The bar hides and window gaps go away.")
                        : qsTr("Turn off the full screen desktop?"),
                        function() { backend.setChoice("fullscreen", turningOn ? "on" : "off") })
                }
            }
        }
}
