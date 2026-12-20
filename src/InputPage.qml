import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

PrefPage {
        SettingLine {
            title: qsTr("Pointer speed")
            hint: qsTr("Lower is slower. Default is 0.")
            ChoiceBox { setting: "pointerSpeed" }
        }
        SettingLine {
            title: qsTr("Keyboard layout")
            Label {
                text: backend.stamp >= 0 ? backend.value("kbLayout") : ""
                color: "white"
                font.pixelSize: 16
            }
        }
        SettingLine {
            title: qsTr("Console keymap")
            Label {
                text: backend.stamp >= 0 ? backend.value("consoleKeymap") : ""
                color: "white"
                font.pixelSize: 16
            }
        }
        SettingLine {
            title: qsTr("X11 layout")
            Label {
                text: backend.stamp >= 0 ? backend.value("x11Layout") : ""
                color: "white"
                font.pixelSize: 16
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 8
            Label {
                text: qsTr("Key repeat is still edited in the input file.")
                color: "#c8c8c8"
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Flow {
                Layout.fillWidth: true
                width: parent.width
                spacing: 8
                PrefButton {
                    text: qsTr("Choose a keyboard layout")
                    onClicked: backend.setChoice("setup.keyboard", "open")
                }
                PrefButton {
                    text: qsTr("Choose an input method")
                    onClicked: backend.setChoice("setup.input", "open")
                }
            }
        }
        SettingLine {
            title: qsTr("Touchpad")
            visible: backend.stamp >= 0 && backend.present("touchpad")
            SwitchBox { setting: "touchpad" }
        }
        SettingLine {
            title: qsTr("Touchscreen")
            visible: backend.stamp >= 0 && backend.present("touchscreen")
            SwitchBox { setting: "touchscreen" }
        }
}
