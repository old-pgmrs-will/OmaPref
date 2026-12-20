import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

PrefPage {
        Label {
            text: qsTr("An agent is saved without launching it. Dictation opens its installer.")
            color: "#c8c8c8"
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
        SettingLine {
            title: qsTr("Terminal")
            ChoiceBox { setting: "terminal" }
        }
        SettingLine {
            title: qsTr("Browser")
            ChoiceBox { setting: "browser" }
        }
        SettingLine {
            title: qsTr("Editor")
            ChoiceBox { setting: "editor" }
        }
        SettingLine {
            title: qsTr("Agent")
            ChoiceBox { setting: "agent" }
        }
        SettingLine {
            title: qsTr("Dictation")
            ChoiceBox { setting: "dictation" }
        }
}
