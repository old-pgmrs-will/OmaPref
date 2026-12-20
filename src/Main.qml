import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: prefWidth > 0 ? prefWidth : 1100
    height: prefHeight > 0 ? prefHeight : 760
    minimumWidth: 860
    minimumHeight: 520
    visible: true
    title: "OmaPref"
    color: "#0e0e10"

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    property bool helpVisible: false
    property string confirmText: ""
    property var confirmAction: null
    property string confirmAccept: qsTr("Discard")

    function ask(text, action, accept) {
        confirmText = text
        confirmAction = action
        confirmAccept = accept === undefined ? qsTr("Turn on") : accept
    }

    function requestQuit() {
        if (backend.idleDirty)
            ask(qsTr("Discard idle times that are not applied?"), function() { Qt.quit() }, qsTr("Discard"))
        else
            Qt.quit()
    }

    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut { sequence: "F1"; context: Qt.ApplicationShortcut; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut { sequence: "Q"; context: Qt.WindowShortcut; enabled: !backend.typing && confirmText === "" && !helpVisible; onActivated: requestQuit() }
    Shortcut { sequence: "Ctrl+Q"; context: Qt.WindowShortcut; onActivated: requestQuit() }
    Shortcut { sequence: "R"; context: Qt.WindowShortcut; enabled: !backend.typing; onActivated: backend.refresh() }
    Shortcut { sequence: "Space"; context: Qt.WindowShortcut; enabled: !backend.typing && confirmText === ""; onActivated: backend.refresh() }
    Shortcut { sequences: [StandardKey.Undo]; context: Qt.WindowShortcut; enabled: !backend.typing; onActivated: backend.undo() }
    Shortcut { sequences: [StandardKey.Redo]; context: Qt.WindowShortcut; enabled: !backend.typing; onActivated: backend.redo() }
    Shortcut { sequence: "1"; context: Qt.WindowShortcut; enabled: !backend.typing; onActivated: backend.page = "appearance" }
    Shortcut { sequence: "2"; context: Qt.WindowShortcut; enabled: !backend.typing; onActivated: backend.page = "display" }
    Shortcut { sequence: "3"; context: Qt.WindowShortcut; enabled: !backend.typing; onActivated: backend.page = "input" }
    Shortcut { sequence: "4"; context: Qt.WindowShortcut; enabled: !backend.typing; onActivated: backend.page = "idle" }
    Shortcut { sequence: "5"; context: Qt.WindowShortcut; enabled: !backend.typing; onActivated: backend.page = "apps" }
    Shortcut { sequence: "6"; context: Qt.WindowShortcut; enabled: !backend.typing; onActivated: backend.page = "system" }
    Shortcut { sequence: "7"; context: Qt.WindowShortcut; enabled: !backend.typing; onActivated: backend.page = "power" }
    Shortcut { sequence: "Escape"; context: Qt.WindowShortcut; onActivated: {
        if (confirmText !== "") confirmText = ""
        else if (helpVisible) helpVisible = false
    } }

    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 16
            spacing: 12

            RowLayout {
                Layout.fillWidth: true
                Label {
                    text: "OmaPref"
                    color: theme.accent
                    font.pixelSize: 22
                }
                Label {
                    text: "v" + Qt.application.version
                    color: "#c8c8c8"
                    font.pixelSize: 14
                }
                Label {
                    text: "·"
                    color: "#c8c8c8"
                    font.pixelSize: 14
                    visible: backend.version !== ""
                }
                Label {
                    text: "Omarchy " + backend.version
                    color: "#c8c8c8"
                    font.pixelSize: 14
                    visible: backend.version !== ""
                }
                Item { Layout.fillWidth: true }
                Label {
                    text: qsTr("Reading settings…")
                    color: "#c8c8c8"
                    visible: backend.busy
                }
                Button {
                    text: qsTr("Refresh")
                    Material.theme: Material.Dark
                    Material.accent: theme.accent
                    Material.roundedScale: theme.radius
                    enabled: !backend.busy
                    onClicked: backend.refresh()
                }
            }

            Rectangle {
                Layout.fillWidth: true
                visible: backend.error !== ""
                color: "#3a2024"
                radius: theme.radius
                implicitHeight: errorLabel.implicitHeight + 16
                Label {
                    id: errorLabel
                    anchors.fill: parent
                    anchors.margins: 8
                    text: backend.error
                    color: "white"
                    wrapMode: Text.WordWrap
                }
            }
            Rectangle {
                Layout.fillWidth: true
                visible: backend.notice !== ""
                color: "#2a2a22"
                radius: theme.radius
                implicitHeight: noticeLabel.implicitHeight + 16
                Label {
                    id: noticeLabel
                    anchors.fill: parent
                    anchors.margins: 8
                    text: backend.notice
                    color: "white"
                    wrapMode: Text.WordWrap
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 16

                Column {
                    Layout.preferredWidth: 200
                    Layout.fillHeight: true
                    spacing: 4
                    Repeater {
                        model: [
                            { id: "appearance", title: qsTr("Appearance") },
                            { id: "display", title: qsTr("Display") },
                            { id: "input", title: qsTr("Input") },
                            { id: "idle", title: qsTr("Idle") },
                            { id: "apps", title: qsTr("Apps") },
                            { id: "system", title: qsTr("System") },
                            { id: "power", title: qsTr("Power") }
                        ]
                        delegate: ItemDelegate {
                            required property var modelData
                            width: 200
                            text: modelData.title
                            highlighted: backend.page === modelData.id
                            Material.theme: Material.Dark
                            Material.accent: theme.accent
                            Material.roundedScale: Math.min(4, theme.radius)
                            onClicked: backend.page = modelData.id
                        }
                    }
                }

                Loader {
                    id: pageLoader
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    source: {
                        switch (backend.page) {
                        case "display": return "qrc:/DisplayPage.qml"
                        case "input": return "qrc:/InputPage.qml"
                        case "idle": return "qrc:/IdlePage.qml"
                        case "apps": return "qrc:/AppsPage.qml"
                        case "system": return "qrc:/SystemPage.qml"
                        case "power": return "qrc:/PowerPage.qml"
                        default: return "qrc:/AppearancePage.qml"
                        }
                    }
                    onLoaded: {
                        item.width = Qt.binding(function() { return pageLoader.width })
                        item.height = Qt.binding(function() { return pageLoader.height })
                        if (item.ask !== undefined)
                            item.ask = win.ask
                    }
                }
            }
        }

        Rectangle {
            anchors.fill: parent
            visible: win.helpVisible
            color: "#cc0e0e10"
            MouseArea { anchors.fill: parent; onClicked: win.helpVisible = false }
            Rectangle {
                anchors.centerIn: parent
                width: Math.min(520, parent.width - 48)
                height: helpColumn.implicitHeight + 32
                color: "#1a1a1f"
                radius: theme.radius
                Column {
                    id: helpColumn
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 8
                    Label { text: qsTr("Shortcuts"); color: theme.accent; font.pixelSize: 18 }
                    Label { width: parent.width; wrapMode: Text.WordWrap; text: "?    " + qsTr("Show this list"); color: "white" }
                    Label { width: parent.width; wrapMode: Text.WordWrap; text: "Q    " + qsTr("Quit"); color: "white" }
                    Label { width: parent.width; wrapMode: Text.WordWrap; text: "R    " + qsTr("Refresh the values"); color: "white" }
                    Label { width: parent.width; wrapMode: Text.WordWrap; text: "Space    " + qsTr("Refresh the values"); color: "white" }
                    Label { width: parent.width; wrapMode: Text.WordWrap; text: "Ctrl+Z    " + qsTr("Undo the last change"); color: "white" }
                    Label { width: parent.width; wrapMode: Text.WordWrap; text: "Ctrl+Shift+Z    " + qsTr("Redo"); color: "white" }
                    Label { width: parent.width; wrapMode: Text.WordWrap; text: "1–7    " + qsTr("Switch page"); color: "white" }
                }
            }
        }

        Rectangle {
            anchors.fill: parent
            visible: win.confirmText !== ""
            color: "#cc0e0e10"
            MouseArea { anchors.fill: parent }
            Rectangle {
                anchors.centerIn: parent
                width: Math.min(480, parent.width - 48)
                height: confirmColumn.implicitHeight + 32
                color: "#1a1a1f"
                radius: theme.radius
                Column {
                    id: confirmColumn
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 16
                    spacing: 16
                    Label {
                        width: parent.width
                        text: win.confirmText
                        color: "white"
                        wrapMode: Text.WordWrap
                        font.pixelSize: 16
                    }
                    Row {
                        spacing: 8
                        Button {
                            text: qsTr("Cancel")
                            Material.theme: Material.Dark
                            Material.accent: theme.accent
                            Material.roundedScale: theme.radius
                            onClicked: win.confirmText = ""
                        }
                        PrefButton {
                            text: win.confirmAccept
                            onClicked: {
                                const action = win.confirmAction
                                win.confirmText = ""
                                if (action)
                                    action()
                            }
                        }
                    }
                }
            }
        }
    }
}
