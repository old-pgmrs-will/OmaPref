import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

PrefPage {
        SettingLine {
            title: qsTr("Theme")
            ChoiceBox { setting: "theme" }
        }
        SettingLine {
            title: qsTr("Background")
            hint: backend.stamp >= 0 ? backend.value("background") : ""
            PrefButton {
                text: qsTr("Next")
                onClicked: backend.setChoice("background.next", "open")
            }
        }
        SettingLine {
            title: qsTr("Font")
            ChoiceBox { setting: "font" }
        }
        SettingLine {
            title: qsTr("CJK glyphs")
            ChoiceBox { setting: "cjk" }
        }
        SettingLine {
            title: qsTr("Text size")
            hint: (backend.stamp >= 0 ? backend.value("textDetail") : "") + "\n" + qsTr("Shell, GTK, and terminal sizes move together.")
            ChoiceBox { setting: "textSize" }
        }

        Label {
            text: qsTr("Bar")
            color: theme.accent
            font.pixelSize: 13
            Layout.topMargin: 8
        }
        SettingLine {
            title: qsTr("Position")
            ChoiceBox { setting: "barPosition" }
        }
        SettingLine {
            title: qsTr("Bar background")
            ChoiceBox { setting: "barBackground" }
        }
        SettingLine {
            title: qsTr("Show the bar")
            SwitchBox { setting: "barVisible" }
        }
        SettingLine {
            title: qsTr("Clock")
            ChoiceBox {
                setting: (backend.stamp >= 0 && (backend.value("barPosition") === "left" || backend.value("barPosition") === "right"))
                         ? "clockVertical" : "clockFormat"
            }
        }
        SettingLine {
            title: qsTr("Battery percent")
            SwitchBox { setting: "batteryPercent" }
        }

        Label {
            text: qsTr("Windows")
            color: theme.accent
            font.pixelSize: 13
            Layout.topMargin: 8
        }
        SettingLine {
            title: qsTr("Gaps")
            SwitchBox { setting: "gaps" }
        }
        SettingLine {
            title: qsTr("Corners")
            ChoiceBox { setting: "corners" }
        }
        SettingLine {
            title: qsTr("Transparency")
            ChoiceBox { setting: "transparency" }
        }
        SettingLine {
            title: qsTr("One window keeps a square ratio")
            SwitchBox { setting: "singleRatio" }
        }
        SettingLine {
            title: qsTr("Animations")
            SwitchBox { setting: "animations" }
        }
        SettingLine {
            title: qsTr("Workspace layout")
            ChoiceBox { setting: "layout" }
        }

        Label {
            text: qsTr("Dock")
            color: theme.accent
            font.pixelSize: 13
            Layout.topMargin: 8
        }
        SettingLine {
            title: qsTr("Position")
            ChoiceBox { setting: "dockPosition" }
        }
        SettingLine {
            title: qsTr("Autohide")
            SwitchBox { setting: "dockAutohide" }
        }
        Label {
            text: qsTr("Pinned apps")
            color: "white"
            font.pixelSize: 16
        }
        Column {
            Layout.fillWidth: true
            spacing: 6
            Repeater {
                model: {
                    const stamp = backend.stamp
                    const text = backend.value("dockPins")
                    return text.length === 0 ? [] : text.split("\n").filter(function(line) { return line.length > 0 })
                }
                delegate: RowLayout {
                    required property string modelData
                    width: parent.width
                    Label {
                        text: modelData
                        color: "white"
                        Layout.fillWidth: true
                        elide: Text.ElideMiddle
                    }
                    PrefButton {
                        accented: false
                        text: qsTr("Unpin")
                        onClicked: backend.setChoice("dock.unpin", modelData)
                    }
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            TextField {
                id: pinField
                Layout.fillWidth: true
                placeholderText: qsTr("Desktop id")
                Material.theme: Material.Dark
                Material.accent: theme.accent
                Material.roundedScale: theme.radius
                enabled: backend.supported && !backend.busy
                onActiveFocusChanged: backend.setTyping(activeFocus)
                onAccepted: pin()
            }
            PrefButton {
                text: qsTr("Pin")
                onClicked: pin()
            }
        }

    function pin() {
        if (pinField.text.length === 0)
            return
        backend.setChoice("dock.pin", pinField.text)
        pinField.text = ""
    }
}
