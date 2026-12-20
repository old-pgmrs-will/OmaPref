import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

Switch {
    id: box
    required property string setting
    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: Math.min(4, theme.radius)
    enabled: backend.supported && !backend.busy
    checked: backend.stamp >= 0 && backend.value(setting) === "on"
    // clicked, not toggled: a binding refresh must not write the setting back.
    onClicked: backend.setChoice(setting, checked ? "on" : "off")
}
