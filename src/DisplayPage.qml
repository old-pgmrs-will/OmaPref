import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

PrefPage {
        SettingLine {
            title: qsTr("Focused monitor scale")
            ChoiceBox { setting: "scale" }
        }
        SettingLine {
            title: qsTr("Night light")
            hint: qsTr("Night light changes the color now. A schedule is still edited in hyprsunset.conf.")
            SwitchBox { setting: "nightlight" }
        }
        SettingLine {
            title: qsTr("Monitors")
            hint: qsTr("Arrangement and resolution are still in the monitor file.")
            Label {
                text: backend.stamp >= 0 ? backend.value("monitors") : ""
                color: "white"
                font.pixelSize: 16
                wrapMode: Text.WordWrap
            }
        }
}
