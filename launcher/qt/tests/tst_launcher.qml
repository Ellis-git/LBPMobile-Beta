import QtQuick
import QtTest
import ".." as Launcher

Item {
    width: 1180
    height: 850
    Launcher.Main { id: appWindow }
    TestCase {
        parent: appWindow.contentItem
        name: "LauncherHitboxes"
        when: windowShown
        function tab(index) { return findChild(appWindow.contentItem, "tab-" + index) }
        function initTestCase() {
            appWindow.requestActivate()
            tryCompare(appWindow, "active", true)
        }
        function test_tabs_data() {
            return [{tag: "desktop", width: 1180}, {tag: "phone", width: 390}]
        }
        function test_tabs(data) {
            appWindow.width = data.width
            wait(100)
            for (let i = 0; i < 6; ++i) {
                let button = tab(i)
                verify(button !== null)
                let points = [[2, button.height / 2], [button.width - 2, button.height / 2],
                              [button.width / 2, 2], [button.width / 2, button.height - 2]]
                for (let point of points) {
                    appWindow.goTo((i + 1) % 6)
                    mouseClick(button, point[0], point[1])
                    tryCompare(appWindow, "page", i)
                }
            }
        }
        function cleanupTestCase() { appWindow.width = 1180 }
        function test_toggle() {
            appWindow.goTo(2)
            let box
            tryVerify(function() {
                box = findChild(appWindow.contentItem, "switch-pad_background")
                return box !== null
            })
            let before = box.checked
            mouseClick(box, box.width - 3, box.height / 2)
            tryCompare(box, "checked", !before)
            compare(launcher.value("pad_background"), !before)
            mouseClick(box, 12, box.height / 2)
            tryCompare(box, "checked", before)
            compare(launcher.value("pad_background"), before)
        }
        function test_touch_editor() {
            appWindow.width = 1180
            appWindow.goTo(2)
            launcher.setValue("touch_pad_buttons", "")
            let button
            tryVerify(function() {
                button = findChild(appWindow.contentItem, "edit-touch")
                return button !== null
            })
            mouseClick(button, button.width / 2, button.height / 2)
            let editor
            tryVerify(function() {
                editor = findChild(appWindow, "touch-editor")
                return editor !== null && editor.visible
            })
            let handle = findChild(appWindow, "touch-resize")
            verify(handle !== null)
            verify(!handle.visible)
            // tap the Cross hit area: it selects, the resize handle appears
            let control = findChild(appWindow, "touch-control-0")
            verify(control !== null)
            mouseClick(control, control.width / 2, control.height / 2)
            tryCompare(handle, "visible", true)
            // drag it 40 design units right; snap rounds onto the 8-unit grid
            mouseDrag(control, control.width / 2, control.height / 2, 40, 0)
            tryVerify(function() {
                return String(launcher.value("touch_pad_buttons")).split(";")[0] === "40,0,100"
            })
            // tapping the background clears the selection
            let stage = findChild(appWindow, "touch-stage")
            verify(stage !== null)
            mouseClick(stage, 8, 8)
            tryCompare(handle, "visible", false)
            // Done saves and closes, keeping the edit
            let done = findChild(appWindow, "touch-done")
            verify(done !== null)
            mouseClick(done, done.width / 2, done.height / 2)
            tryCompare(editor, "visible", false)
            compare(String(launcher.value("touch_pad_buttons")).split(";")[0], "40,0,100")
            // reopen, drag again, then Cancel must restore the snapshot from open
            mouseClick(button, button.width / 2, button.height / 2)
            tryVerify(function() { return editor.visible })
            control = findChild(appWindow, "touch-control-0")
            verify(control !== null)
            mouseDrag(control, control.width / 2, control.height / 2, 32, 0)
            tryVerify(function() {
                return String(launcher.value("touch_pad_buttons")).split(";")[0] === "72,0,100"
            })
            let cancel = findChild(appWindow, "touch-cancel")
            verify(cancel !== null)
            mouseClick(cancel, cancel.width / 2, cancel.height / 2)
            tryCompare(editor, "visible", false)
            compare(String(launcher.value("touch_pad_buttons")).split(";")[0], "40,0,100")
        }
    }
}
