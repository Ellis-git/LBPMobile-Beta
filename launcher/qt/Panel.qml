import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: panel
    default property alias content: body.data
    property string title: ""
    color: ApplicationWindow.window ? ApplicationWindow.window.uiPanelColor : "#161d2c"
    border.color: ApplicationWindow.window ? ApplicationWindow.window.uiAccentColor : "#a6cf39"
    border.width: 1
    radius: 16
    implicitHeight: contents.implicitHeight + 28
    ColumnLayout {
        id: contents
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 14
        spacing: 9
        Label {
            text: panel.title.toUpperCase()
            color: ApplicationWindow.window ? ApplicationWindow.window.uiTextColor : "#e2e7ec"
            font.pixelSize: 14
            Layout.fillWidth: true
        }
        Rectangle {
            color: ApplicationWindow.window ? ApplicationWindow.window.uiAccentColor : "#a6cf39"
            Layout.preferredWidth: 88
            Layout.preferredHeight: 2
            opacity: 0.85
        }
        ColumnLayout {
            id: body
            Layout.fillWidth: true
            spacing: 10
        }
    }
}
