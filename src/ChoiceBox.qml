import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

ComboBox {
    id: box
    required property string setting
    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius
    implicitWidth: 280
    textRole: "label"
    valueRole: "value"
    enabled: backend.supported && !backend.busy && count > 0
    model: {
        const stamp = backend.stamp
        return backend.options(setting)
    }

    function sync() {
        const index = indexOfValue(backend.value(setting))
        if (index >= 0 && index !== currentIndex)
            currentIndex = index
    }

    onModelChanged: sync()
    onSettingChanged: sync()
    Component.onCompleted: sync()
    Connections {
        target: backend
        function onStampChanged() { box.sync() }
    }
    onActivated: function(index) {
        const chosen = valueAt(index)
        if (chosen !== backend.value(setting))
            backend.setChoice(setting, chosen)
    }
}
