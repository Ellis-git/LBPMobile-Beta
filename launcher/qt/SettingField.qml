import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: root
    required property var field
    signal browse(string key)
    property var current: {
        let revision = launcher.revision
        return launcher.value(field.key)
    }
    spacing: 3
    Layout.fillWidth: true
    Layout.minimumWidth: 0

    Label {
        visible: root.field.type !== "switch"
        text: root.field.label
        color: ApplicationWindow.window ? ApplicationWindow.window.uiTextColor : "#e0e5ed"
        font.pixelSize: 15
    }
    ComboBox {
        id: choice
        visible: root.field.type === "combo"
        Layout.fillWidth: true
        implicitHeight: 44
        model: root.field.options || []
        textRole: "label"
        valueRole: "value"
        // A free-chosen value (e.g. a #rrggbb button colour) is not in the preset list;
        // show it instead of an empty box.
        displayText: currentIndex >= 0 ? currentText : String(root.current || "")
        currentIndex: {
            let options = root.field.options || []
            for (let i = 0; i < options.length; ++i)
                if (options[i].value === String(root.current)) return i
            return -1
        }
        onActivated: function(index) {
            launcher.setValue(root.field.key, model[index].value)
            // Fields can exclude one another: the button colour and the button gradient are never
            // both in play, so choosing one resets the other to its neutral value.
            var excludes = root.field.excludes || {}
            for (var key in excludes) launcher.setValue(key, excludes[key])
        }
        contentItem: Text {
            text: choice.displayText
            color: ApplicationWindow.window ? ApplicationWindow.window.palette.text : "#eef2f8"
            font: choice.font
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
            leftPadding: 10
            rightPadding: 28
        }
        background: Rectangle {
            color: ApplicationWindow.window ? ApplicationWindow.window.uiSurfaceColor : "#252f42"
            border.color: ApplicationWindow.window ? ApplicationWindow.window.uiAccentColor : "#52617b"
            radius: 5
        }
        indicator: Item {
            width: 14
            height: 10
            x: choice.width - width - 12
            y: (choice.height - height) / 2
            Rectangle { x: 0; y: 3; width: 8; height: 2; rotation: 45; color: "#2fe0b8" }
            Rectangle { x: 6; y: 3; width: 8; height: 2; rotation: -45; color: "#2fe0b8" }
        }
        delegate: ItemDelegate {
            id: option
            required property var modelData
            required property int index
            width: choice.width
            text: modelData.label
            contentItem: Text {
                text: option.text
                color: ApplicationWindow.window ? ApplicationWindow.window.palette.text : "#eef2f8"
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
            }
            background: Rectangle {
                color: option.highlighted
                    ? (ApplicationWindow.window ? ApplicationWindow.window.uiPanelColor : "#3b5140")
                    : (ApplicationWindow.window ? ApplicationWindow.window.uiSurfaceColor : "#242e40")
            }
            highlighted: choice.highlightedIndex === index
        }
    }
    CheckBox {
        id: check
        objectName: "switch-" + root.field.key
        visible: root.field.type === "switch"
        Layout.fillWidth: true
        implicitHeight: 44
        text: root.field.label
        checked: root.current === true || String(root.current) === "1"
        onClicked: launcher.setValue(root.field.key, checked)
        contentItem: Text {
            text: check.text
        color: ApplicationWindow.window ? ApplicationWindow.window.uiTextColor : "#e0e5ed"
            font: check.font
            leftPadding: check.indicator.width + 9
            verticalAlignment: Text.AlignVCenter
            wrapMode: Text.WordWrap
        }
        indicator: Rectangle {
            implicitWidth: 24
            implicitHeight: 24
            x: 4
            y: (check.height - height) / 2
            color: check.checked
                ? (ApplicationWindow.window ? ApplicationWindow.window.uiAccentColor : "#a6cf39")
                : (ApplicationWindow.window ? ApplicationWindow.window.uiSurfaceColor : "#252f42")
            border.color: ApplicationWindow.window ? ApplicationWindow.window.uiAccentColor : "#a6cf39"
            radius: 5
            Item {
                anchors.fill: parent
                visible: check.checked
                Rectangle { x: 4; y: 13; width: 8; height: 2; rotation: 45; color: "#152016" }
                Rectangle { x: 9; y: 11; width: 13; height: 2; rotation: -50; color: "#152016" }
            }
        }
    }
    RowLayout {
        visible: root.field.type === "slider"
        Layout.fillWidth: true
        Slider {
            id: slider
            Layout.fillWidth: true
            implicitHeight: 44
            from: root.field.min || 0
            to: root.field.max || 1
            stepSize: root.field.step || 1
            value: root.field.type === "slider" ? Number(root.current) : 0
            onMoved: launcher.setValue(root.field.key, value.toFixed(root.field.decimals || 0))
        }
        Label {
            text: root.field.decimals ? Number(root.current).toFixed(root.field.decimals) : String(root.current)
            color: ApplicationWindow.window ? ApplicationWindow.window.uiAccentColor : "#b9d85c"
            Layout.preferredWidth: 52
        }
    }
    RowLayout {
        visible: root.field.type === "text" || root.field.type === "password" || root.field.type === "folder"
        Layout.fillWidth: true
        TextField {
            id: edit
            Layout.fillWidth: true
            implicitHeight: 44
            text: String(root.current || "")
            echoMode: root.field.type === "password" && !showPassword.checked ? TextInput.Password : TextInput.Normal
            selectByMouse: true
            color: ApplicationWindow.window ? ApplicationWindow.window.palette.text : "#eef2f8"
            background: Rectangle {
                color: ApplicationWindow.window ? ApplicationWindow.window.uiSurfaceColor : "#252f42"
                border.color: edit.activeFocus
                    ? (ApplicationWindow.window ? ApplicationWindow.window.uiAccentColor : "#a6cf39")
                    : (ApplicationWindow.window && ApplicationWindow.window.uiDark ? "#52617b" : "#b9c2d0")
                radius: 5
            }
            onTextEdited: launcher.setValue(root.field.key, text)
            onEditingFinished: launcher.setValue(root.field.key, root.field.type === "password" ? text : text.trim())
        }
        CheckBox {
            id: showPassword
            visible: root.field.type === "password"
            text: "Show"
        }
        LauncherButton {
            visible: root.field.type === "folder"
            text: "Browse"
            implicitHeight: 44
            onClicked: root.browse(root.field.key)
        }
    }
    Label {
        visible: !!root.field.help
        text: root.field.help || ""
        color: ApplicationWindow.window ? ApplicationWindow.window.uiMutedTextColor : "#a5b0c1"
        font.pixelSize: 12
        wrapMode: Text.WordWrap
        Layout.fillWidth: true
    }
}
