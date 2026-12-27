import QtQuick
import QtQuick.Controls

Button {
    id: button
    property bool primary: false
    implicitHeight: 44
    implicitWidth: Math.max(72, contentItem.implicitWidth + 26)
    padding: 8
    contentItem: Text {
        text: button.text
        font.family: button.font.family
        font.pixelSize: button.font.pixelSize > 0 ? button.font.pixelSize : 16
        font.bold: true
        color: button.enabled ? "#ffffff" : "#a0a9b7"
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    background: Rectangle {
        radius: 7
        color: !button.enabled ? "#343d4d" : button.down
               ? (ApplicationWindow.window ? ApplicationWindow.window.uiAccentColor : "#5a7e28")
               : button.primary
                 ? (ApplicationWindow.window ? ApplicationWindow.window.uiAccentColor : "#79a821")
                 : (ApplicationWindow.window ? ApplicationWindow.window.uiButtonColor : "#2462ad")
        border.color: button.activeFocus
            ? (ApplicationWindow.window ? ApplicationWindow.window.uiTextColor : "#c6e36a") : "transparent"
    }
}
