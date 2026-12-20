import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

RowLayout {
    id: root
    property string title: ""
    property string hint: ""
    default property alias body: body.data
    Layout.fillWidth: true
    spacing: 16

    ColumnLayout {
        Layout.fillWidth: true
        spacing: 2
        Label {
            text: root.title
            font.pixelSize: 16
            color: "white"
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
            visible: root.title !== ""
        }
        Label {
            text: root.hint
            color: "#c8c8c8"
            font.pixelSize: 13
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
            visible: root.hint !== ""
        }
    }

    Row {
        id: body
        spacing: 8
        Layout.alignment: Qt.AlignVCenter
    }
}
