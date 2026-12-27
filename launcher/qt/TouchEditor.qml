import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "LauncherModel.js" as Model

// Direct-manipulation touch controller editor (PPSSPP style): the letterboxed
// 1280x576 game layout is the control surface. Tap a control to select it, drag
// it to move, pull the corner handle to resize; the panel below carries the
// exact numbers. The global pad transform mirrors touch_layout() in
// src/runtime_launcher_menu.c (scale around 640,288 then translate), and
// per-button entries are dx,dy,scale triples in TBA_* order in touch_pad_buttons.
Dialog {
    id: editor
    objectName: "touch-editor"
    parent: Overlay.overlay
    x: 0
    y: 0
    width: parent ? parent.width : 1180
    height: parent ? parent.height : 850
    margins: 0
    padding: 0
    modal: true
    focus: true

    // The application window, passed in by Main.qml, for the colour theme.
    property var win: null
    readonly property color bg: win ? win.uiBackgroundColor : "#171e2c"
    readonly property color headerColor: win ? win.uiHeaderColor : "#101622"
    readonly property color panelTone: win ? win.uiPanelColor : "#161d2c"
    readonly property color accent: win ? win.uiAccentColor : "#a6cf39"
    readonly property color textColor: win ? win.uiTextColor : "#e0e5ed"
    readonly property color muted: win ? win.uiMutedTextColor : "#a5b0c1"

    property int selected: -1          // TBA_* index of the highlighted control
    property bool showGrid: false
    property bool snap: true
    property bool committed: false     // Done: skip the revert that onClosed runs
    property var snapshot: {}

    readonly property real userScale: {
        const revision = launcher.revision
        const n = Number(launcher.value("touch_pad_scale"))
        return (isNaN(n) ? 100 : Math.max(50, Math.min(150, n))) / 100
    }
    readonly property real padX: {
        const revision = launcher.revision
        const n = Number(launcher.value("touch_pad_x"))
        return isNaN(n) ? 0 : Math.max(-260, Math.min(260, n))
    }
    readonly property real padY: {
        const revision = launcher.revision
        const n = Number(launcher.value("touch_pad_y"))
        return isNaN(n) ? 0 : Math.max(-160, Math.min(160, n))
    }
    readonly property real padOpacity: {
        const revision = launcher.revision
        const n = Number(launcher.value("touch_pad_opacity"))
        return (isNaN(n) ? 80 : Math.max(0, Math.min(100, n))) / 100
    }

    /* ---- touch_pad_buttons: 20 positional entries, dx,dy[,scale] per TBA_* ---- */

    function entries() {
        const revision = launcher.revision
        const raw = String(launcher.value("touch_pad_buttons") || "")
        const parts = raw.length ? raw.split(";") : []
        const out = []
        for (let i = 0; i < 20; ++i) {
            const pair = String(parts[i] || "").split(",")
            const per = pair.length > 2 ? Number(pair[2]) : NaN
            out.push({
                dx: Number(pair[0]) || 0,
                dy: Number(pair[1]) || 0,
                per: isNaN(per) ? 100 : Math.max(30, Math.min(300, per))
            })
        }
        return out
    }
    function writeEntries(list) {
        const parts = []
        for (let i = 0; i < 20; ++i) {
            const e = list[i]
            parts.push(Math.round(e.dx) + "," + Math.round(e.dy) + "," + Math.round(e.per))
        }
        launcher.setValue("touch_pad_buttons", parts.join(";"))
    }
    function offsetOf(index) { return entries()[index] }
    function setOffset(index, dx, dy, per) {
        const list = entries()
        list[index] = { dx: dx, dy: dy, per: per }
        writeEntries(list)
    }
    function controlOf(index) {
        const list = Model.touchControls
        for (let i = 0; i < list.length; ++i)
            if (list[i].index === index) return list[i]
        return null
    }
    function labelOf(index) {
        const c = controlOf(index)
        return c ? c.label : ""
    }

    /* ---- geometry: base art rect -> per-button size + offset -> global pad ---- */

    function preRect(c) {
        if (!c) return { x: 0, y: 0, w: 0, h: 0 }
        const e = offsetOf(c.index)
        const w = c.w * e.per / 100
        const h = c.h * e.per / 100
        return { x: c.x + c.w / 2 - w / 2 + e.dx, y: c.y + c.h / 2 - h / 2 + e.dy, w: w, h: h }
    }
    function gRect(r) {
        const s = userScale
        return {
            x: (r.x - 640) * s + 640 + padX,
            y: (r.y - 288) * s + 288 + padY,
            w: r.w * s,
            h: r.h * s
        }
    }
    function stageRect(c) { return gRect(preRect(c)) }
    function stageToDesign(x, y) {
        const s = userScale
        return { x: (x - 640 - padX) / s + 640, y: (y - 288 - padY) / s + 288 }
    }

    /* ---- actions ---- */

    function resetSelected() {
        if (selected >= 0) setOffset(selected, 0, 0, 100)
    }
    function resetLayout() {
        launcher.setValue("touch_pad_scale", "100")
        launcher.setValue("touch_pad_x", "0")
        launcher.setValue("touch_pad_y", "0")
        launcher.setValue("touch_pad_opacity", "80")
        launcher.setValue("touch_pad_buttons", "")
    }
    function takeSnapshot() {
        snapshot = {
            buttons: String(launcher.value("touch_pad_buttons") || ""),
            scale: String(launcher.value("touch_pad_scale") || "100"),
            x: String(launcher.value("touch_pad_x") || "0"),
            y: String(launcher.value("touch_pad_y") || "0"),
            opacity: String(launcher.value("touch_pad_opacity") || "80")
        }
    }
    function revertSnapshot() {
        if (!snapshot || snapshot.buttons === undefined) return
        launcher.setValue("touch_pad_buttons", snapshot.buttons)
        launcher.setValue("touch_pad_scale", snapshot.scale)
        launcher.setValue("touch_pad_x", snapshot.x)
        launcher.setValue("touch_pad_y", snapshot.y)
        launcher.setValue("touch_pad_opacity", snapshot.opacity)
    }
    function finish(commit) {
        if (commit) {
            committed = true
            launcher.save()
        }
        close()
    }
    onOpened: {
        committed = false
        selected = -1
        takeSnapshot()
    }
    onClosed: {
        if (!committed)
            revertSnapshot()
        committed = false
    }

    contentItem: Item {
        anchors.fill: parent
        clip: true

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            /* ---- toolbar ---- */
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 56
                color: editor.headerColor
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    spacing: 8
                    Label {
                        text: "TOUCH CONTROLLER"
                        visible: editor.width >= 720
                        color: editor.accent
                        font.pixelSize: 15
                        font.bold: true
                    }
                    Label {
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        color: editor.muted
                        font.pixelSize: 13
                        elide: Text.ElideRight
                        text: editor.selected < 0
                            ? "Tap a control to select it, drag it to move, pull the corner handle to resize. Drag the background to move the whole controller."
                            : "Moving " + editor.labelOf(editor.selected) + " — drag it on the layout, or type the numbers below."
                    }
                    LauncherButton {
                        visible: editor.width >= 560
                        objectName: "touch-grid"
                        text: editor.showGrid ? "Grid: on" : "Grid: off"
                        onClicked: editor.showGrid = !editor.showGrid
                    }
                    LauncherButton {
                        visible: editor.width >= 560
                        objectName: "touch-snap"
                        text: editor.snap ? "Snap: on" : "Snap: off"
                        onClicked: editor.snap = !editor.snap
                    }
                    LauncherButton {
                        objectName: "touch-reset"
                        text: "Reset"
                        onClicked: editor.resetLayout()
                    }
                    LauncherButton {
                        objectName: "touch-cancel"
                        text: "Cancel"
                        onClicked: editor.finish(false)
                    }
                    LauncherButton {
                        objectName: "touch-done"
                        primary: true
                        text: "Done"
                        onClicked: editor.finish(true)
                    }
                }
            }

            /* ---- the stage: the game's own 1280x576 layout ---- */
            Item {
                id: preview
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                property real gameScale: Math.max(0.01, Math.min(width / 1280, height / 576))
                property real offsetX: (width - 1280 * gameScale) / 2
                property real offsetY: (height - 576 * gameScale) / 2

                Rectangle {
                    anchors.fill: parent
                    color: editor.bg
                }
                Item {
                    id: stage
                    x: preview.offsetX
                    y: preview.offsetY
                    width: 1280
                    height: 576
                    scale: preview.gameScale
                    transformOrigin: Item.TopLeft

                    Rectangle {
                        anchors.fill: parent
                        color: "#0d1015"
                        border.color: editor.accent
                        border.width: 1
                        opacity: 1
                    }
                    Item {
                        anchors.fill: parent
                        visible: editor.showGrid
                        opacity: 0.09
                        Repeater {
                            model: Math.floor(1280 / 64) + 1
                            delegate: Rectangle {
                                required property int index
                                x: index * 64
                                width: 1
                                height: 576
                                color: "#ffffff"
                            }
                        }
                        Repeater {
                            model: Math.floor(576 / 64) + 1
                            delegate: Rectangle {
                                required property int index
                                y: index * 64
                                width: 1280
                                height: 1
                                color: "#ffffff"
                            }
                        }
                    }

                    /* the pad, transformed exactly like the game's touch_layout() */
                    Item {
                        id: pad
                        width: 1280
                        height: 576
                        transformOrigin: Item.Center
                        scale: editor.userScale
                        x: 640 * (1 - editor.userScale) + editor.padX
                        y: 288 * (1 - editor.userScale) + editor.padY
                        opacity: editor.padOpacity

                        Repeater {
                            model: Model.touchControls
                            delegate: Item {
                                required property var modelData
                                readonly property var c: modelData
                                readonly property var pr: editor.preRect(c)
                                x: pr.x
                                y: pr.y
                                width: pr.w
                                height: pr.h

                                Rectangle {
                                    anchors.fill: parent
                                    radius: Math.min(width, height) * 0.18
                                    color: "#1a1d24"
                                    opacity: 0.5
                                }
                                Image {
                                    id: art
                                    anchors.fill: parent
                                    visible: !!c.art
                                    source: c.art || ""
                                    fillMode: Image.PreserveAspectFit
                                    asynchronous: true
                                    smooth: true
                                    mipmap: true
                                    transform: [
                                        Rotation {
                                            origin.x: art.width / 2
                                            origin.y: art.height / 2
                                            angle: c.rotate180 ? 180 : 0
                                        },
                                        Scale {
                                            origin.x: art.width / 2
                                            origin.y: art.height / 2
                                            yScale: c.flipY ? -1 : 1
                                        }
                                    ]
                                }
                                Rectangle {
                                    visible: !!c.pill
                                    anchors.fill: parent
                                    radius: 4
                                    color: "#fafafa"
                                    border.color: "#151515"
                                    border.width: 1
                                    Label {
                                        anchors.centerIn: parent
                                        text: "Pause"
                                        color: "#111111"
                                        font.pixelSize: Math.max(9, parent.height * 0.55)
                                    }
                                }
                            }
                        }
                    }

                    /* background drag: moves the whole pad; a press clears the selection */
                    MouseArea {
                        id: backgroundDrag
                        objectName: "touch-stage"
                        anchors.fill: parent
                        z: 1
                        property real startX: 0
                        property real startY: 0
                        property real originX: 0
                        property real originY: 0
                        onPressed: function(mouse) {
                            editor.selected = -1
                            startX = mouse.x
                            startY = mouse.y
                            originX = editor.padX
                            originY = editor.padY
                        }
                        onPositionChanged: function(mouse) {
                            if (!pressed)
                                return
                            let nx = originX + (mouse.x - startX)
                            let ny = originY + (mouse.y - startY)
                            if (editor.snap) {
                                nx = Math.round(nx / 8) * 8
                                ny = Math.round(ny / 8) * 8
                            }
                            launcher.setValue("touch_pad_x", Math.max(-260, Math.min(260, nx)).toFixed(0))
                            launcher.setValue("touch_pad_y", Math.max(-160, Math.min(160, ny)).toFixed(0))
                        }
                    }

                    /* hit areas and outlines, in stage space on top of the pad */
                    Repeater {
                        model: Model.touchControls
                        delegate: Item {
                            required property var modelData
                            readonly property var c: modelData
                            readonly property var sr: editor.stageRect(c)
                            x: sr.x
                            y: sr.y
                            width: sr.w
                            height: sr.h
                            z: 2

                            Rectangle {
                                anchors.fill: parent
                                radius: 2
                                color: "transparent"
                                border.width: editor.selected === c.index ? 2 : 1
                                border.color: editor.selected === c.index ? editor.accent : "#ffffff"
                                opacity: editor.selected === c.index ? 1 : 0.22
                            }
                            MouseArea {
                                id: controlDrag
                                objectName: "touch-control-" + c.index
                                anchors.fill: parent
                                property real startX: 0
                                property real startY: 0
                                property real originDx: 0
                                property real originDy: 0
                                onPressed: function(mouse) {
                                    editor.selected = c.index
                                    startX = sr.x + mouse.x
                                    startY = sr.y + mouse.y
                                    const e = editor.offsetOf(c.index)
                                    originDx = e.dx
                                    originDy = e.dy
                                }
                                onPositionChanged: function(mouse) {
                                    if (!pressed)
                                        return
                                    const s = editor.userScale
                                    if (s <= 0)
                                        return
                                    let dx = originDx + (sr.x + mouse.x - startX) / s
                                    let dy = originDy + (sr.y + mouse.y - startY) / s
                                    if (editor.snap) {
                                        dx = Math.round(dx / 8) * 8
                                        dy = Math.round(dy / 8) * 8
                                    }
                                    editor.setOffset(c.index, dx, dy, editor.offsetOf(c.index).per)
                                }
                            }
                        }
                    }

                    /* resize handle for the selected control */
                    Rectangle {
                        id: resizeHandle
                        objectName: "touch-resize"
                        visible: editor.selected >= 0
                        z: 3
                        readonly property var selRect: editor.selected >= 0
                            ? editor.stageRect(editor.controlOf(editor.selected))
                            : { x: 0, y: 0, w: 0, h: 0 }
                        width: Math.max(20, 24 / preview.gameScale)
                        height: width
                        x: selRect.x + selRect.w - width / 2
                        y: selRect.y + selRect.h - height / 2
                        radius: 4
                        color: editor.accent
                        border.color: "#10131a"
                        border.width: 1
                        Rectangle {
                            anchors.centerIn: parent
                            width: parent.width * 0.45
                            height: Math.max(1, parent.height * 0.09)
                            radius: 1
                            color: "#10131a"
                            opacity: 0.75
                            rotation: -45
                        }
                        MouseArea {
                            id: resizeDrag
                            anchors.fill: parent
                            property real startX: 0
                            property real startY: 0
                            property real cx: 0
                            property real cy: 0
                            property real baseHalfW: 1
                            property real baseHalfH: 1
                            onPressed: function(mouse) {
                                const c = editor.controlOf(editor.selected)
                                if (!c)
                                    return
                                startX = resizeHandle.x + mouse.x
                                startY = resizeHandle.y + mouse.y
                                const r = editor.preRect(c)
                                cx = r.x + r.w / 2
                                cy = r.y + r.h / 2
                                baseHalfW = c.w / 2
                                baseHalfH = c.h / 2
                            }
                            onPositionChanged: function(mouse) {
                                if (!pressed || editor.selected < 0)
                                    return
                                const c = editor.controlOf(editor.selected)
                                if (!c)
                                    return
                                const p = editor.stageToDesign(resizeHandle.x + mouse.x, resizeHandle.y + mouse.y)
                                const px = p.x - cx
                                const py = p.y - cy
                                const base = Math.sqrt(baseHalfW * baseHalfW + baseHalfH * baseHalfH)
                                if (base <= 0)
                                    return
                                let per = Math.sqrt(px * px + py * py) / base * 100
                                per = Math.max(30, Math.min(300, per))
                                if (editor.snap)
                                    per = Math.round(per / 5) * 5
                                const e = editor.offsetOf(c.index)
                                editor.setOffset(c.index, e.dx, e.dy, per)
                            }
                        }
                    }

                    /* name chip above the selected control */
                    Rectangle {
                        id: selectionChip
                        visible: editor.selected >= 0
                        z: 4
                        readonly property var selRect: editor.selected >= 0
                            ? editor.stageRect(editor.controlOf(editor.selected))
                            : { x: 0, y: 0, w: 0, h: 0 }
                        width: chipText.implicitWidth + 18
                        height: 24
                        radius: 6
                        color: editor.accent
                        x: Math.max(0, Math.min(1280 - width, selRect.x + selRect.w / 2 - width / 2))
                        y: Math.max(2, selRect.y - height - 6)
                        Label {
                            id: chipText
                            anchors.centerIn: parent
                            text: editor.labelOf(editor.selected)
                            color: "#10131a"
                            font.pixelSize: 12
                            font.bold: true
                        }
                    }
                }
            }

            /* ---- numeric panel ---- */
            Rectangle {
                id: panel
                Layout.fillWidth: true
                Layout.leftMargin: 10
                Layout.rightMargin: 10
                Layout.bottomMargin: 10
                implicitHeight: panelGrid.implicitHeight + 20
                radius: 12
                color: editor.panelTone
                border.color: editor.accent
                border.width: 1

                GridLayout {
                    id: panelGrid
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 10
                    columns: panel.width >= 1100 ? 6 : panel.width >= 760 ? 3 : 2
                    columnSpacing: 12
                    rowSpacing: 10

                    /* selected control: name, position, size, actions */
                    Rectangle {
                        visible: editor.selected >= 0
                        Layout.preferredWidth: ctxName.implicitWidth + 18
                        Layout.preferredHeight: 30
                        radius: 6
                        color: editor.accent
                        Label {
                            id: ctxName
                            anchors.centerIn: parent
                            text: editor.labelOf(editor.selected)
                            color: "#10131a"
                            font.pixelSize: 13
                            font.bold: true
                        }
                    }
                    RowLayout {
                        visible: editor.selected >= 0
                        Layout.fillWidth: true
                        Label {
                            text: "X " + Math.round(ctxX.value)
                            color: editor.textColor
                            font.pixelSize: 13
                            Layout.preferredWidth: 62
                        }
                        Slider {
                            id: ctxX
                            Layout.fillWidth: true
                            Layout.minimumWidth: 60
                            from: -640
                            to: 640
                            stepSize: 1
                            value: {
                                const revision = launcher.revision
                                return editor.selected >= 0 ? editor.offsetOf(editor.selected).dx : 0
                            }
                            onMoved: {
                                if (editor.selected < 0)
                                    return
                                const e = editor.offsetOf(editor.selected)
                                editor.setOffset(editor.selected, value, e.dy, e.per)
                            }
                        }
                    }
                    RowLayout {
                        visible: editor.selected >= 0
                        Layout.fillWidth: true
                        Label {
                            text: "Y " + Math.round(ctxY.value)
                            color: editor.textColor
                            font.pixelSize: 13
                            Layout.preferredWidth: 62
                        }
                        Slider {
                            id: ctxY
                            Layout.fillWidth: true
                            Layout.minimumWidth: 60
                            from: -288
                            to: 288
                            stepSize: 1
                            value: {
                                const revision = launcher.revision
                                return editor.selected >= 0 ? editor.offsetOf(editor.selected).dy : 0
                            }
                            onMoved: {
                                if (editor.selected < 0)
                                    return
                                const e = editor.offsetOf(editor.selected)
                                editor.setOffset(editor.selected, e.dx, value, e.per)
                            }
                        }
                    }
                    RowLayout {
                        visible: editor.selected >= 0
                        Layout.fillWidth: true
                        Label {
                            text: "Size " + Math.round(ctxSize.value) + "%"
                            color: editor.textColor
                            font.pixelSize: 13
                            Layout.preferredWidth: 76
                        }
                        Slider {
                            id: ctxSize
                            Layout.fillWidth: true
                            Layout.minimumWidth: 60
                            from: 30
                            to: 300
                            stepSize: 1
                            value: {
                                const revision = launcher.revision
                                return editor.selected >= 0 ? editor.offsetOf(editor.selected).per : 100
                            }
                            onMoved: {
                                if (editor.selected < 0)
                                    return
                                const e = editor.offsetOf(editor.selected)
                                editor.setOffset(editor.selected, e.dx, e.dy, value)
                            }
                        }
                    }
                    LauncherButton {
                        visible: editor.selected >= 0
                        objectName: "touch-reset-button"
                        text: "Reset button"
                        onClicked: editor.resetSelected()
                    }
                    LauncherButton {
                        visible: editor.selected >= 0
                        objectName: "touch-deselect"
                        text: "Deselect"
                        onClicked: editor.selected = -1
                    }
                    Label {
                        visible: editor.selected < 0
                        Layout.columnSpan: Math.min(3, panelGrid.columns)
                        Layout.fillWidth: true
                        color: editor.muted
                        font.pixelSize: 13
                        wrapMode: Text.WordWrap
                        text: "Nothing selected. Tap a control on the layout to move or resize it; the sliders below move or scale the whole controller."
                    }

                    /* the whole-pad controls, always visible */
                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: "Opacity " + Math.round(gOpacity.value) + "%"
                            color: editor.textColor
                            font.pixelSize: 13
                            Layout.preferredWidth: 96
                        }
                        Slider {
                            id: gOpacity
                            Layout.fillWidth: true
                            Layout.minimumWidth: 60
                            from: 0
                            to: 100
                            stepSize: 1
                            value: {
                                const revision = launcher.revision
                                const n = Number(launcher.value("touch_pad_opacity"))
                                return isNaN(n) ? 80 : n
                            }
                            onMoved: launcher.setValue("touch_pad_opacity", value.toFixed(0))
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: "Size " + Math.round(gScale.value) + "%"
                            color: editor.textColor
                            font.pixelSize: 13
                            Layout.preferredWidth: 96
                        }
                        Slider {
                            id: gScale
                            Layout.fillWidth: true
                            Layout.minimumWidth: 60
                            from: 50
                            to: 150
                            stepSize: 1
                            value: {
                                const revision = launcher.revision
                                const n = Number(launcher.value("touch_pad_scale"))
                                return isNaN(n) ? 100 : n
                            }
                            onMoved: launcher.setValue("touch_pad_scale", value.toFixed(0))
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: "Pos X " + Math.round(gX.value)
                            color: editor.textColor
                            font.pixelSize: 13
                            Layout.preferredWidth: 96
                        }
                        Slider {
                            id: gX
                            Layout.fillWidth: true
                            Layout.minimumWidth: 60
                            from: -260
                            to: 260
                            stepSize: 1
                            value: {
                                const revision = launcher.revision
                                const n = Number(launcher.value("touch_pad_x"))
                                return isNaN(n) ? 0 : n
                            }
                            onMoved: launcher.setValue("touch_pad_x", value.toFixed(0))
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: "Pos Y " + Math.round(gY.value)
                            color: editor.textColor
                            font.pixelSize: 13
                            Layout.preferredWidth: 96
                        }
                        Slider {
                            id: gY
                            Layout.fillWidth: true
                            Layout.minimumWidth: 60
                            from: -160
                            to: 160
                            stepSize: 1
                            value: {
                                const revision = launcher.revision
                                const n = Number(launcher.value("touch_pad_y"))
                                return isNaN(n) ? 0 : n
                            }
                            onMoved: launcher.setValue("touch_pad_y", value.toFixed(0))
                        }
                    }
                    LauncherButton {
                        objectName: "touch-reset-layout"
                        text: "Reset layout"
                        onClicked: editor.resetLayout()
                    }
                }
            }
        }
    }
}
