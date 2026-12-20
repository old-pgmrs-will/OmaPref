import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

Button {
    id: control
    property bool accented: true

    Material.theme: Material.Dark
    Material.accent: theme.accent
    font.pixelSize: 14
    leftPadding: 14
    rightPadding: 14
    topPadding: 8
    bottomPadding: 8
    enabled: backend.supported && !backend.busy
    implicitWidth: label.implicitWidth + leftPadding + rightPadding
    implicitHeight: Math.max(36, label.implicitHeight + topPadding + bottomPadding)

    background: Rectangle {
        radius: theme.radius
        color: {
            if (!control.enabled)
                return "#2a2a30"
            if (!control.accented)
                return control.down ? "#3a3a44" : "#2c2c34"
            return control.down ? Qt.darker(theme.accent, 1.12) : theme.accent
        }
        border.width: control.accented ? 0 : 1
        border.color: "#8a8a92"
    }

    contentItem: Text {
        id: label
        text: control.text
        font: control.font
        color: !control.enabled ? "#9a9a9a" : control.accented ? theme.accentForeground : "white"
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
}
