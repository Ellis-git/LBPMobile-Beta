import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: dialog
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(480, parent ? parent.width - 24 : 480)
    height: Math.min(390, parent ? parent.height - 24 : 390)
    modal: true
    title: controller ? "Controller binding" : "Keyboard binding"
    property string actionKey
    property string actionLabel
    property bool controller: false
    function openFor(key, label, pad) {
        actionKey = key
        actionLabel = label
        controller = pad
        edit.text = launcher.binding(key, pad)
        open()
    }
    background: Rectangle {
        color: ApplicationWindow.window ? ApplicationWindow.window.uiPanelColor : "#1b2434"
        border.color: ApplicationWindow.window ? ApplicationWindow.window.uiAccentColor : "#2fe0b8"
        radius: 12
    }
    contentItem: ColumnLayout {
        spacing: 10
        Label { text: dialog.actionLabel; color: ApplicationWindow.window ? ApplicationWindow.window.uiAccentColor : "#2fe0b8"; font.bold: true }
        Label {
            text: dialog.controller ? "Choose up to two inputs." : "Choose up to four keys, separated by commas."
            color: ApplicationWindow.window ? ApplicationWindow.window.uiTextColor : "#d1d8e3"
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
        TextField {
            id: edit
            Layout.fillWidth: true
            color: ApplicationWindow.window ? ApplicationWindow.window.palette.text : "#eef2f8"
            background: Rectangle {
                color: ApplicationWindow.window ? ApplicationWindow.window.uiSurfaceColor : "#252f42"
                border.color: ApplicationWindow.window && ApplicationWindow.window.uiDark ? "#52617b" : "#b9c2d0"
                radius: 5
            }
            placeholderText: "No binding"
            selectByMouse: true
        }
        ComboBox {
            id: options
            Layout.fillWidth: true
            model: dialog.controller ? launcher.controllerOptions : launcher.keyboardOptions
        }
        RowLayout {
            Layout.fillWidth: true
            LauncherButton {
                text: "Add input"
                onClicked: edit.text = edit.text.trim().length ? edit.text + ", " + options.currentText : options.currentText
            }
            LauncherButton { text: "Clear"; onClicked: edit.text = "" }
        }
    }
    footer: DialogButtonBox {
        LauncherButton { text: "Cancel"; DialogButtonBox.buttonRole: DialogButtonBox.RejectRole; onClicked: dialog.close() }
        LauncherButton {
            text: "Apply"
            primary: true
            DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
            onClicked: if (launcher.setBinding(dialog.actionKey, dialog.controller, edit.text)) dialog.close()
        }
    }
}
