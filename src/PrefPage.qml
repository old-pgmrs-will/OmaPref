import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ScrollView {
    id: scroll
    clip: true
    bottomPadding: 16
    ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

    default property alias contents: column.data

    ColumnLayout {
        id: column
        width: scroll.availableWidth
        spacing: 14
    }
}
