import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs as Dialogs
import QtQuick.Effects
import "LauncherModel.js" as Model

ApplicationWindow {
    id: window
    // Android can be much wider than the desktop design window. Starting the
    // top-level window at that screen's logical size avoids Qt letterboxing the
    // launcher into its desktop 1180x850 aspect ratio.
    width: Qt.platform.os === "android" ? Screen.width : 1180
    height: Qt.platform.os === "android" ? Screen.height : 850
    visibility: Qt.platform.os === "android" ? Window.FullScreen : Window.Windowed
    minimumWidth: 360
    minimumHeight: 480
    visible: true
    title: "LBPMobile"
    property string launcherThemeName: {
        let revision = launcher.revision
        return String(launcher.value("launcher_theme") || "lbp3")
    }
    property real launcherScaleFactor: {
        let revision = launcher.revision
        return Math.max(70, Math.min(130, Number(launcher.value("launcher_scale")) || 100)) / 100
    }
    // Light/dark mode: "system" follows the device (Qt.styleHints.colorScheme), "dark" and "light" are fixed.
    property string launcherMode: {
        let revision = launcher.revision
        return String(launcher.value("launcher_dark_mode") || "system")
    }
    property bool uiDark: {
        if (launcherMode === "dark") return true
        if (launcherMode === "light") return false
        return Qt.styleHints.colorScheme !== Qt.ColorScheme.Light
    }
    // Grass cyan: the buttons and the accent, on both light and dark.
    property color uiGrassCyan: "#2fe0b8"
    // Buttons take a flat colour OR a gradient, never both at once: while a gradient is chosen it
    // wins, and the Appearance tab resets the other setting whenever one of the two is picked.
    property string uiButtonColorName: {
        let revision = launcher.revision
        return String(launcher.value("launcher_button_color") || "default")
    }
    property string uiButtonGradientName: {
        let revision = launcher.revision
        return String(launcher.value("launcher_button_gradient") || "none")
    }
    property bool uiGradientActive: uiButtonGradientName !== "none"
    function uiButtonSolidColour(name) {
        // A free-chosen #rrggbb from the Appearance tab's colour dialog.
        if (/^#[0-9a-fA-F]{3,8}$/.test(String(name))) return String(name)
        if (name === "lime") return "#a6cf39"
        if (name === "blue") return "#2462ad"
        if (name === "teal") return "#17a886"
        if (name === "berry") return "#ef88c6"
        if (name === "orange") return "#f28c28"
        if (name === "violet") return "#8b6cf0"
        return uiGrassCyan
    }
    function uiGradientStops(name) {
        if (name === "lime") return ["#b7e34a", "#4f9d1f"]
        if (name === "blue") return ["#3b8fe0", "#2b3f9e"]
        if (name === "sunset") return ["#ff9a3c", "#e0455f"]
        if (name === "berry") return ["#f39ad0", "#8b4bb8"]
        return ["#43ecc6", "#0e9e8a"]
    }
    // The grass-cyan aura around buttons; the Appearance tab can switch it off.
    property bool uiGlow: {
        let revision = launcher.revision
        return String(launcher.value("launcher_button_glow")) !== "false"
    }
    // The night palette (darkened) for dark, the same hues lifted for daylight in light.
    // Dark mode is deliberately near-black; Ocean stays a true blue-dark rather than grey.
    property color uiBackgroundColor: uiDark
        ? (launcherThemeName === "ocean" ? "#03102a" : launcherThemeName === "berry" ? "#07040a"
           : launcherThemeName === "craft" ? "#080604" : "#010203")
        : (launcherThemeName === "ocean" ? "#e6f2f5" : launcherThemeName === "berry" ? "#f5eaf4"
           : launcherThemeName === "craft" ? "#f4ede2" : "#eef1f6")
    property color uiPanelColor: uiDark
        ? (launcherThemeName === "ocean" ? "#071a3d" : launcherThemeName === "berry" ? "#120a18"
           : launcherThemeName === "craft" ? "#151009" : "#070a10")
        : "#ffffff"
    property color uiSurfaceColor: uiDark
        ? (launcherThemeName === "ocean" ? "#0c1e42" : launcherThemeName === "berry" ? "#1e1428"
           : launcherThemeName === "craft" ? "#20190f" : "#10151e")
        : (launcherThemeName === "ocean" ? "#d2e6ec" : launcherThemeName === "berry" ? "#ecdcee"
           : launcherThemeName === "craft" ? "#e8dccb" : "#dfe5ee")
    property color uiHeaderColor: uiDark
        ? (launcherThemeName === "ocean" ? "#01081a" : launcherThemeName === "berry" ? "#040207"
           : launcherThemeName === "craft" ? "#050402" : "#000000")
        : (launcherThemeName === "ocean" ? "#dceef2" : launcherThemeName === "berry" ? "#f0e2ef"
           : launcherThemeName === "craft" ? "#efe6d7" : "#e8ecf3")
    property color uiButtonColor: uiButtonSolidColour(uiButtonColorName)
    property color uiGradientFrom: uiGradientStops(uiButtonGradientName)[0]
    property color uiGradientTo: uiGradientStops(uiButtonGradientName)[1]
    property color uiAccentColor: uiGrassCyan
    property color uiTextColor: uiDark
        ? (launcherThemeName === "craft" ? "#f4ebdd" : "#e6eaf2")
        : (launcherThemeName === "craft" ? "#2a2013" : "#1a2230")
    property color uiMutedTextColor: uiDark
        ? (launcherThemeName === "craft" ? "#bda98c" : "#96a1b3")
        : (launcherThemeName === "craft" ? "#6f6047" : "#5a6478")
    color: uiBackgroundColor
    palette.window: uiBackgroundColor
    palette.windowText: uiTextColor
    palette.base: uiSurfaceColor
    palette.text: uiDark ? "#eef2f8" : "#16202e"
    palette.button: uiButtonColor
    palette.buttonText: "#ffffff"
    palette.highlight: uiAccentColor
    palette.highlightedText: "#ffffff"
    font.family: fredoka.name
    property int page: 0
    property bool moreCounters: false
    property string folderKey: ""
    property var pages: [gamePage, friendsPage, controlsPage, menuPage, extrasPage, debugPage]
    FontLoader { id: fredoka; source: "qrc:/Fredoka.ttf" }

    function browse(key) {
        if (Qt.platform.os === "android") {
            launcher.chooseFolder(key)
        } else {
            folderKey = key
            folderDialog.open()
        }
    }
    function goTo(index) {
        page = index
        scrollViewport.contentY = 0
    }
    function bindingText(key, pad) {
        let revision = launcher.revision
        let result = launcher.binding(key, pad)
        return result.length ? result : (pad ? "Controller" : "Keyboard")
    }

    Item {
        id: launcherCanvas
        width: parent.width / window.launcherScaleFactor
        height: parent.height / window.launcherScaleFactor
        x: (parent.width - width) / 2
        y: (parent.height - height) / 2
        scale: window.launcherScaleFactor
        transformOrigin: Item.Center
    ColumnLayout {
        anchors.fill: parent
        spacing: 0
        Rectangle {
            color: window.uiHeaderColor
            Layout.fillWidth: true
            Layout.preferredHeight: 46
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 14
                spacing: 8
                Image { source: "qrc:/logo.png"; sourceSize.width: 34; sourceSize.height: 34; Layout.preferredWidth: 34; Layout.preferredHeight: 34 }
                // The LBPMobile wordmark stands in for the old text label, top-left.
                Image {
                    source: "qrc:/lbpm.png"
                    sourceSize.width: 156
                    sourceSize.height: 39
                    Layout.preferredWidth: 156
                    Layout.preferredHeight: 39
                    fillMode: Image.PreserveAspectFit
                    mipmap: true
                }
                Label { text: "0.2.1 beta"; color: window.uiMutedTextColor; font.pixelSize: 13 }
                Item { Layout.fillWidth: true }
                Label { text: launcher.architecture; color: window.uiMutedTextColor; font.pixelSize: 12 }
            }
        }
        Rectangle {
            id: banner
            Layout.fillWidth: true
            Layout.preferredHeight: window.height < 600 ? 90 : 138
            color: window.uiButtonColor
            clip: true
            gradient: Gradient {
                GradientStop { position: 0; color: window.uiButtonColor }
                GradientStop { position: 1; color: window.uiBackgroundColor }
            }
            Image {
                anchors.fill: parent
                source: launcher.banner
                fillMode: Image.PreserveAspectCrop
                cache: false
                asynchronous: true
                visible: status === Image.Ready
            }
            Image {
                anchors.right: parent.right
                anchors.rightMargin: 18
                anchors.verticalCenter: parent.verticalCenter
                width: Math.min(parent.height - 16, 120)
                height: width
                source: "qrc:/logo.png"
                fillMode: Image.PreserveAspectFit
                visible: launcher.banner.toString().length === 0
            }
            Rectangle {
                anchors.fill: parent
                gradient: Gradient {
                    GradientStop { position: 0; color: "#00000000" }
                    GradientStop { position: 1; color: "#b0101725" }
                }
            }
            Label {
                anchors.left: parent.left
                anchors.leftMargin: 18
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 12
                width: parent.width - 36
                text: launcher.gameTitle
                color: window.uiAccentColor
                style: Text.Outline
                styleColor: window.uiTextColor
                font.bold: true
                font.pixelSize: window.width < 600 ? 23 : 30
                elide: Text.ElideRight
            }
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 52
            color: window.uiHeaderColor
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                /* Connected tabs: six joined segments in one bar. The active one is a lit pill
                   that slides between them — no underline — and it blurs while it travels. */
                Rectangle {
                    id: tabBar
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.topMargin: 5
                    Layout.bottomMargin: 5
                    radius: 11
                    color: window.uiSurfaceColor
                    border.width: 1
                    border.color: Qt.rgba(1, 1, 1, 0.07)

                    Repeater {
                        model: 5
                        Rectangle {
                            x: tabBar.width / 6 * (index + 1)
                            y: tabBar.height * 0.24
                            width: 1
                            height: tabBar.height * 0.52
                            color: Qt.rgba(1, 1, 1, 0.10)
                        }
                    }
                    /* the light around the active tab: an accent halo, always blurred */
                    Rectangle {
                        id: tabGlow
                        x: tabIndicator.x - 3
                        y: tabIndicator.y - 2
                        width: tabIndicator.width + 6
                        height: tabIndicator.height + 4
                        radius: tabIndicator.radius + 2
                        color: window.uiAccentColor
                        opacity: 0.4
                        layer.enabled: true
                        layer.effect: MultiEffect {
                            blurMax: 18
                            blur: 1
                        }
                    }
                    Rectangle {
                        id: tabIndicator
                        readonly property real targetX: tabs.itemAt(window.page) ? tabs.itemAt(window.page).x : 0
                        readonly property real targetW: tabs.itemAt(window.page) ? tabs.itemAt(window.page).width
                                                                                 : tabBar.width / 6
                        x: targetX
                        y: 4
                        width: targetW
                        height: tabBar.height - 8
                        radius: height / 2
                        clip: true
                        color: window.uiAccentColor
                        gradient: Gradient {
                            GradientStop { position: 0; color: Qt.lighter(window.uiAccentColor, 1.25) }
                            GradientStop { position: 1; color: window.uiAccentColor }
                        }
                        Behavior on x {
                            NumberAnimation { duration: 150; easing.type: Easing.OutCubic }
                        }
                        Behavior on width {
                            NumberAnimation { duration: 150; easing.type: Easing.OutCubic }
                        }
                        /* motion blur: smeared by how far it still has to travel, sharp on landing */
                        layer.enabled: true
                        layer.effect: MultiEffect {
                            blurMax: 24
                            blur: Math.min(1, (Math.abs(tabIndicator.x - tabIndicator.targetX)
                                               + Math.abs(tabIndicator.width - tabIndicator.targetW)) / 120)
                        }
                        /* the sheen: light falling across the top of the pill */
                        Rectangle {
                            anchors.fill: parent
                            radius: parent.radius
                            gradient: Gradient {
                                GradientStop { position: 0; color: Qt.rgba(1, 1, 1, 0.45) }
                                GradientStop { position: 0.55; color: Qt.rgba(1, 1, 1, 0.06) }
                                GradientStop { position: 1; color: Qt.rgba(1, 1, 1, 0) }
                            }
                        }
                    }
                    Row {
                        id: tabRow
                        anchors.fill: parent
                        Repeater {
                            id: tabs
                            model: ["Game", "Friends", "Controls", "Appearance", "Extras", "Debug"]
                            Item {
                                required property int index
                                required property string modelData
                                objectName: "tab-" + index
                                /* six tabs have to fit a phone: the labels shrink with the window */
                                width: tabBar.width / 6
                                height: tabBar.height
                                Label {
                                    anchors.centerIn: parent
                                    text: modelData
                                    font.bold: true
                                    font.pixelSize: window.width < 600 ? 12 : 16
                                    color: window.page === index ? "#ffffff" : window.uiMutedTextColor
                                    Behavior on color {
                                        ColorAnimation { duration: 150 }
                                    }
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: window.goTo(index)
                                }
                            }
                        }
                    }
                }
            }
        }
        ScrollView {
            id: scroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: availableWidth
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            clip: true
            Flickable {
                id: scrollViewport
                contentWidth: width
                contentHeight: pageColumn.implicitHeight
                clip: true
                ColumnLayout {
                    id: pageColumn
                    width: scrollViewport.width
                    spacing: 0
                    Loader {
                    id: pageLoader
                    Layout.fillWidth: true
                    Layout.margins: window.width < 600 ? 10 : 18
                        sourceComponent: window.pages[window.page]
                    }
                }
            }
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: footerColumn.implicitHeight + 12
            color: window.uiHeaderColor
            ColumnLayout {
                id: footerColumn
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                spacing: 4
                Label {
                    Layout.fillWidth: true
                    text: launcher.message.length ? launcher.message : launcher.status
                    color: window.uiAccentColor
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    LauncherButton { text: "Play"; primary: true; Layout.fillWidth: true; onClicked: launcher.play() }
                    LauncherButton { text: "Saves"; Layout.fillWidth: true; onClicked: saveManagerDialog.open() }
                    LauncherButton { text: "Report"; Layout.fillWidth: true; onClicked: reportDialog.open() }
                    LauncherButton { text: "Log"; Layout.fillWidth: true; onClicked: logDialog.open() }
                }
            }
        }
    }
    }

    Component {
        id: gamePage
        ColumnLayout {
            spacing: 12
            Panel {
                title: "Game folder"
                Layout.fillWidth: true
                SettingField { field: Model.folders[0]; onBrowse: function(key) { window.browse(key) } }
                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: launcher.status
                    color: window.uiAccentColor
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }
                    LauncherButton { text: "Set up"; primary: true; onClicked: setupDialog.open() }
                }
            }
            Panel {
                title: "Settings"
                Layout.fillWidth: true
                GridLayout {
                    Layout.fillWidth: true
                    columns: width >= 680 ? 2 : 1
                    uniformCellWidths: true
                    columnSpacing: 18
                    rowSpacing: 9
                    Repeater {
                        model: Model.game
                        SettingField { required property var modelData; field: modelData }
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10
                    LauncherButton {
                        text: "Optimize for Android"
                        onClicked: launcher.applyAndroidPerformancePreset()
                    }
                    Label {
                        Layout.fillWidth: true
                        text: "Uses 720p and 30 fps, and records draws on a worker thread."
                        color: window.uiMutedTextColor
                        wrapMode: Text.WordWrap
                    }
                }
            }
            Panel {
                title: "Save file"
                Layout.fillWidth: true
                RowLayout {
                    Layout.fillWidth: true
                    ComboBox {
                        Layout.fillWidth: true
                        model: launcher.saveNames
                        currentIndex: {
                            let revision = launcher.revision
                            return launcher.saveNames.indexOf(String(launcher.value("save_file")))
                        }
                        onActivated: function(index) {
                            launcher.setValue("save_file", model[index])
                            launcher.save()
                        }
                    }
                    LauncherButton {
                        text: "New"
                        onClicked: { saveDialog.mode = "new"; saveDialog.open() }
                    }
                    LauncherButton {
                        text: "Manage"
                        enabled: String(launcher.value("save_file")) !== "Main"
                        onClicked: { saveDialog.mode = "rename"; saveDialog.open() }
                    }
                }
                Label {
                    text: "Each save has separate progress. Settings and account are shared."
                    color: window.uiMutedTextColor
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }
            Panel {
                title: "Online"
                Layout.fillWidth: true
                GridLayout {
                    Layout.fillWidth: true
                    columns: width >= 680 ? 2 : 1
                    uniformCellWidths: true
                    columnSpacing: 18
                    Repeater {
                        model: Model.online
                        SettingField { required property var modelData; field: modelData }
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    LauncherButton {
                        text: "Create account"
                        onClicked: {
                            let name = String(launcher.value("online_name"))
                            let pass = String(launcher.value("password"))
                            launcher.notify(!/^[a-zA-Z0-9_-]{3,16}$/.test(name) || pass.length < 8
                                ? "Use a 3–16 character name and a password of at least 8 characters."
                                : "Account sign-in is unavailable in this build.")
                        }
                    }
                    LauncherButton {
                        /* the lbppc.com sign-in (runtime_signin.c): the browser does the typing */
                        text: launcher.accountUser.length ? "Sign out" : "Sign in with lbppc.com"
                        onClicked: launcher.accountUser.length ? launcher.signOut() : launcher.signIn()
                    }
                }
                Label {
                    Layout.fillWidth: true
                    visible: launcher.accountState.length > 0
                    text: launcher.accountState
                    color: window.uiAccentColor
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
            }
        }
    }
    Component {
        id: friendsPage
        /* the shadNet list (runtime_friends.cpp): the players who may join this player's game -
           requests to answer, friends online first, requests sent, each with its own action */
        ColumnLayout {
            id: friendsRoot
            spacing: 12
            property string confirmName: ""   /* the friend whose Remove became "Remove?" */
            Component.onCompleted: launcher.showFriends()
            Timer {
                id: confirmTimer
                interval: 4000
                onTriggered: friendsRoot.confirmName = ""
            }
            function sendRequest() {
                const name = friendName.text.trim()
                launcher.addFriend(name)
                /* mirror the core's own check so a name it refuses stays typed */
                const me = String(launcher.accountUser).toLowerCase() ||
                           String(launcher.value("online_name")).toLowerCase()
                if (/^[A-Za-z0-9_-]{3,16}$/.test(name) && name.toLowerCase() !== me)
                    friendName.text = ""
            }
            Panel {
                title: "Friends"
                Layout.fillWidth: true
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    TextField {
                        id: friendName
                        Layout.fillWidth: true
                        placeholderText: "Their online name"
                        selectByMouse: true
                        /* the palette has no placeholder colour: set it and the field's skin so the
                           hint and what the player types both show, as in SettingField */
                        color: window.palette.text
                        placeholderTextColor: window.uiMutedTextColor
                        background: Rectangle {
                            color: window.uiSurfaceColor
                            border.color: friendName.activeFocus ? window.uiAccentColor : "#52617b"
                            radius: 5
                        }
                        onAccepted: friendsRoot.sendRequest()
                    }
                    LauncherButton {
                        text: "Add"
                        primary: true
                        onClicked: friendsRoot.sendRequest()
                    }
                }
                Label {
                    Layout.fillWidth: true
                    visible: launcher.friendsStatus.length > 0
                    text: launcher.friendsStatus
                    color: window.uiAccentColor
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 10
                    visible: launcher.friendsState === "ready"

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4
                        visible: requestModel.count > 0
                        Label {
                            text: "FRIEND REQUESTS (" + requestModel.count + ")"
                            color: window.uiAccentColor
                            font.pixelSize: 13
                            font.bold: true
                        }
                        Repeater {
                            id: requestModel
                            model: launcher.friendList.filter(e => e.section === "received")
                            delegate: RowLayout {
                                Layout.fillWidth: true
                                spacing: 8
                                Label {
                                    text: modelData.name
                                    font.pixelSize: 14
                                    Layout.fillWidth: true
                                    elide: Text.ElideRight
                                }
                                LauncherButton {
                                    text: "Decline"
                                    font.pixelSize: 13
                                    onClicked: launcher.removeFriend(modelData.name)
                                }
                                LauncherButton {
                                    text: "Accept"
                                    primary: true
                                    font.pixelSize: 13
                                    onClicked: launcher.addFriend(modelData.name)
                                }
                            }
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4
                        Label {
                            Layout.fillWidth: true
                            text: {
                                const roster = launcher.friendList.filter(e => e.section === "friends")
                                const online = roster.filter(e => e.online).length
                                return "FRIENDS (" + roster.length + ")" +
                                    (online > 0 ? "   " + online + " online" : "")
                            }
                            color: window.uiAccentColor
                            font.pixelSize: 13
                            font.bold: true
                        }
                        Repeater {
                            id: rosterModel
                            model: launcher.friendList.filter(e => e.section === "friends")
                            delegate: RowLayout {
                                Layout.fillWidth: true
                                spacing: 8
                                Rectangle {
                                    width: 10
                                    height: 10
                                    radius: 5
                                    color: modelData.online ? "#5fbf4a" : "#5a6278"
                                    Layout.alignment: Qt.AlignVCenter
                                }
                                Label {
                                    text: modelData.name
                                    font.pixelSize: 14
                                }
                                Label {
                                    text: modelData.online ? "online" : "offline"
                                    font.pixelSize: 12
                                    color: modelData.online ? "#5fbf4a" : window.uiMutedTextColor
                                }
                                Item { Layout.fillWidth: true }
                                LauncherButton {
                                    /* the first click asks once more, the second removes (4 s) */
                                    text: friendsRoot.confirmName === modelData.name ? "Remove?" : "Remove"
                                    font.pixelSize: 13
                                    onClicked: {
                                        if (friendsRoot.confirmName === modelData.name) {
                                            friendsRoot.confirmName = ""
                                            launcher.removeFriend(modelData.name)
                                        } else {
                                            friendsRoot.confirmName = modelData.name
                                            confirmTimer.restart()
                                        }
                                    }
                                }
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            visible: rosterModel.count === 0
                            text: "No friends yet. Type a friend's online name above and press Add; "
                                + "once they accept, they show here and can join your game."
                            color: window.uiMutedTextColor
                            font.pixelSize: 13
                            wrapMode: Text.WordWrap
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4
                        visible: sentModel.count > 0
                        Label {
                            text: "SENT REQUESTS (" + sentModel.count + ")"
                            color: window.uiMutedTextColor
                            font.pixelSize: 13
                            font.bold: true
                        }
                        Repeater {
                            id: sentModel
                            model: launcher.friendList.filter(e => e.section === "sent")
                            delegate: RowLayout {
                                Layout.fillWidth: true
                                spacing: 8
                                Label {
                                    text: modelData.name
                                    color: window.uiMutedTextColor
                                    font.pixelSize: 14
                                    Layout.fillWidth: true
                                    elide: Text.ElideRight
                                }
                                LauncherButton {
                                    text: "Cancel"
                                    font.pixelSize: 13
                                    onClicked: launcher.removeFriend(modelData.name)
                                }
                            }
                        }
                    }
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 6
                Label {
                    Layout.fillWidth: true
                    text: "Find people to play with, get help and hear about updates:"
                    color: window.uiMutedTextColor
                    wrapMode: Text.WordWrap
                    horizontalAlignment: Text.AlignHCenter
                }
                // The Join-Discord artwork stands in for the old text button (open on tap).
                Image {
                    id: joinDiscordArt
                    source: "qrc:/joindiscord_nobg.png"
                    sourceSize.width: 640
                    sourceSize.height: 360
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: Math.min(friendsRoot.width - 32, 340)
                    Layout.preferredHeight: width * 9 / 16
                    fillMode: Image.PreserveAspectFit
                    mipmap: true
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: PointingHandCursor
                        onClicked: launcher.openLink("https://discord.gg/YqfBQCU4vc")
                    }
                }
            }
        }
    }
    Component {
        id: controlsPage
        ColumnLayout {
            spacing: 12
            Panel {
                title: "Controls"
                Layout.fillWidth: true
                GridLayout {
                    Layout.fillWidth: true
                    columns: width >= 680 ? 2 : 1
                    uniformCellWidths: true
                    Repeater {
                        model: Model.controls
                        SettingField { required property var modelData; field: modelData }
                    }
                }
            }
            Panel {
                title: "Touch controller"
                Layout.fillWidth: true
                GridLayout {
                    Layout.fillWidth: true
                    columns: 1
                    Repeater {
                        model: Model.touch
                        SettingField { required property var modelData; field: modelData }
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    LauncherButton {
                        text: "Edit Touch Controller"
                        objectName: "edit-touch"
                        primary: true
                        onClicked: touchEditor.open()
                    }
                    LauncherButton {
                        text: "Test Gyroscope"
                        onClicked: gyroTestDialog.open()
                    }
                }
            }
            Panel {
                title: "Buttons"
                Layout.fillWidth: true
                Label {
                    text: "Choose a keyboard or controller binding for each action."
                    color: window.uiMutedTextColor
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
                Repeater {
                    model: launcher.actions
                    RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        Label {
                            text: modelData.label
                            color: window.uiTextColor
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                        }
                        LauncherButton {
                            text: window.bindingText(modelData.key, false)
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                            onClicked: bindingDialog.openFor(modelData.key, modelData.label, false)
                        }
                        LauncherButton {
                            text: window.bindingText(modelData.key, true)
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                            onClicked: bindingDialog.openFor(modelData.key, modelData.label, true)
                        }
                    }
                }
                LauncherButton { text: "Reset bindings"; onClicked: resetDialog.open() }
            }
        }
    }
    Component {
        id: menuPage
        ColumnLayout {
            spacing: 12
            Panel {
                title: "Launcher appearance"
                Layout.fillWidth: true
                Label {
                    text: "Change the launcher colours and scale. Changes preview immediately; save them here to keep them next time."
                    color: window.uiMutedTextColor
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
                GridLayout {
                    Layout.fillWidth: true
                    columns: width >= 680 ? 2 : 1
                    uniformCellWidths: true
                    Repeater {
                        model: Model.launcherAppearance
                        SettingField { required property var modelData; field: modelData }
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    LauncherButton {
                        text: "Save launcher appearance"
                        primary: true
                        onClicked: launcher.save()
                    }
                    Label {
                        text: "Current scale: " + Math.round(window.launcherScaleFactor * 100) + "%"
                        color: window.uiAccentColor
                        Layout.fillWidth: true
                    }
                }
                // Free colour choose: any button colour at all, not just the presets above.
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10
                    LauncherButton {
                        text: "Free colour..."
                        onClicked: colorDialog.open()
                    }
                    Rectangle {
                        Layout.preferredWidth: 56
                        Layout.preferredHeight: 34
                        radius: 6
                        color: window.uiButtonColor
                        border.color: window.uiMutedTextColor
                        border.width: 1
                    }
                    Label {
                        Layout.fillWidth: true
                        text: "Pick any colour for the buttons. Presets above overwrite it."
                        color: window.uiMutedTextColor
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }
    }
    Component {
        id: extrasPage
        ColumnLayout {
            spacing: 12
            Panel {
                title: "Performance counters"
                Layout.fillWidth: true
                GridLayout {
                    Layout.fillWidth: true
                    columns: width >= 680 ? 2 : 1
                    uniformCellWidths: true
                    Repeater {
                        model: window.moreCounters ? Model.counters.concat(Model.moreCounters) : Model.counters
                        SettingField { required property var modelData; field: modelData }
                    }
                }
                LauncherButton {
                    text: window.moreCounters ? "Show fewer" : "Show more"
                    onClicked: window.moreCounters = !window.moreCounters
                }
            }
            Panel {
                title: "Extras"
                Layout.fillWidth: true
                GridLayout {
                    Layout.fillWidth: true
                    columns: width >= 680 ? 2 : 1
                    uniformCellWidths: true
                    Repeater {
                        model: Model.extras
                        SettingField { required property var modelData; field: modelData }
                    }
                }
            }
            Panel {
                title: "Trophy key"
                Layout.fillWidth: true
                Label {
                    text: "Enter your own 32-digit hexadecimal trophy key."
                    color: window.uiMutedTextColor
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
                TextField {
                    id: trophyKey
                    Layout.fillWidth: true
                    text: launcher.trophyKey()
                    echoMode: showKey.checked ? TextInput.Normal : TextInput.Password
                    selectByMouse: true
                }
                RowLayout {
                    CheckBox { id: showKey; text: "Show" }
                    LauncherButton { text: "Save key"; onClicked: launcher.saveTrophyKey(trophyKey.text) }
                }
            }
        }
    }
    Component {
        id: debugPage
        ColumnLayout {
            spacing: 12
            Panel {
                title: "Diagnostics"
                Layout.fillWidth: true
                GridLayout {
                    Layout.fillWidth: true
                    columns: width >= 680 ? 2 : 1
                    uniformCellWidths: true
                    Repeater {
                        model: Model.diagnostics
                        SettingField { required property var modelData; field: modelData }
                    }
                }
            }
            Panel {
                title: "Maintenance"
                Layout.fillWidth: true
                LauncherButton { text: "Clear shader cache"; onClicked: cacheDialog.open() }
                LauncherButton { text: "Set up game folders"; onClicked: setupDialog.open() }
            }
        }
    }

    Dialogs.FolderDialog {
        id: folderDialog
        title: "Choose a folder"
        onAccepted: launcher.setFolder(window.folderKey, selectedFolder)
    }
    // Free colour choose (Appearance tab): any #rrggbb for the buttons; a preset above
    // overwrites it, and picking one here turns the gradient off like the presets do.
    Dialogs.ColorDialog {
        id: colorDialog
        title: "Free button colour"
        onAccepted: {
            launcher.setValue("launcher_button_gradient", "none")
            launcher.setValue("launcher_button_color", String(selectedColor))
        }
    }
    BindingDialog { id: bindingDialog }
    Dialog {
        id: saveManagerDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(440, parent ? parent.width - 24 : 440)
        modal: true
        title: "Saved game data"
        contentItem: ColumnLayout {
            Label {
                text: "Choose which saved game the next Play uses. Each save keeps its own progress; settings and account are shared."
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            ComboBox {
                id: saveManagerChoice
                Layout.fillWidth: true
                model: launcher.saveNames
                currentIndex: {
                    let revision = launcher.revision
                    return launcher.saveNames.indexOf(String(launcher.value("save_file")))
                }
                onActivated: function(index) {
                    launcher.setValue("save_file", model[index])
                    launcher.save()
                }
            }
            RowLayout {
                Layout.fillWidth: true
                LauncherButton {
                    text: "New save"
                    Layout.fillWidth: true
                    onClicked: { saveManagerDialog.close(); saveDialog.mode = "new"; saveDialog.open() }
                }
                LauncherButton {
                    text: "Manage save"
                    Layout.fillWidth: true
                    enabled: String(launcher.value("save_file")) !== "Main"
                    onClicked: { saveManagerDialog.close(); saveDialog.mode = "rename"; saveDialog.open() }
                }
            }
            Label {
                text: "Deleting a named save moves it to the backup folder. Main cannot be renamed or deleted."
                color: window.uiMutedTextColor
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
        }
        footer: DialogButtonBox {
            LauncherButton { text: "Close"; DialogButtonBox.buttonRole: DialogButtonBox.RejectRole; onClicked: saveManagerDialog.close() }
        }
    }
    Dialog {
        id: saveDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(440, parent ? parent.width - 24 : 440)
        modal: true
        property string mode: "new"
        title: mode === "new" ? "New save file" : mode === "archive" ? "Move save to backups?" : "Rename save file"
        onAboutToShow: saveName.text = mode === "new" ? "" : String(launcher.value("save_file"))
        contentItem: ColumnLayout {
            Label {
                visible: saveDialog.mode === "archive"
                text: "The save will be moved to the backup folder."
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            TextField {
                id: saveName
                visible: saveDialog.mode !== "archive"
                Layout.fillWidth: true
                placeholderText: "Save name"
                selectByMouse: true
            }
            LauncherButton {
                visible: saveDialog.mode === "rename"
                text: "Move to backups"
                onClicked: saveDialog.mode = "archive"
            }
        }
        footer: DialogButtonBox {
            LauncherButton { text: "Cancel"; DialogButtonBox.buttonRole: DialogButtonBox.RejectRole; onClicked: saveDialog.close() }
            LauncherButton {
                text: "Apply"; primary: true; DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
                onClicked: {
                    let ok = saveDialog.mode === "new" ? launcher.createSave(saveName.text)
                           : saveDialog.mode === "rename" ? launcher.renameSave(saveName.text) : launcher.archiveSave()
                    if (ok) saveDialog.close()
                }
            }
        }
    }
    Dialog {
        id: setupDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(640, parent ? parent.width - 24 : 640)
        height: Math.min(610, parent ? parent.height - 24 : 610)
        modal: true
        title: "Set up game folders"
        contentItem: ScrollView {
            id: setupScroll
            contentWidth: availableWidth
            clip: true
            ColumnLayout {
                width: setupScroll.availableWidth
                spacing: 12
                Label {
                    text: "Select the game folder and the folder containing the prepared files."
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
                Repeater {
                    model: Model.folders
                    SettingField { required property var modelData; field: modelData; onBrowse: function(key) { window.browse(key) } }
                }
                LauncherButton {
                    text: "Android storage access"
                    visible: Qt.platform.os === "android"
                    onClicked: launcher.storageSettings()
                }
            }
        }
        footer: DialogButtonBox {
            LauncherButton {
                text: "Done"; primary: true
                DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
                onClicked: setupDialog.close()
            }
        }
    }
    Dialog {
        id: logDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(850, parent ? parent.width - 24 : 850)
        height: Math.min(600, parent ? parent.height - 24 : 600)
        modal: true
        title: "Game log"
        property string logText
        onAboutToShow: logText = launcher.readLog()
        contentItem: ScrollView {
            id: logScroll
            clip: true
            TextArea {
                width: logScroll.availableWidth
                text: logDialog.logText
                readOnly: true
                selectByMouse: true
                wrapMode: TextEdit.Wrap
            }
        }
        footer: DialogButtonBox {
            LauncherButton {
                text: "Close"; DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
                onClicked: logDialog.close()
            }
        }
    }
    Dialog {
        id: reportDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(440, parent ? parent.width - 24 : 440)
        height: Math.min(250, parent ? parent.height - 24 : 250)
        modal: true
        title: "Share a report"
        contentItem: Label {
            text: "The ZIP contains settings and up to 4 MB of the game log. Logs may contain local paths. Review the destination before sharing."
            wrapMode: Text.WordWrap
            padding: 8
        }
        footer: DialogButtonBox {
            LauncherButton { text: "Cancel"; DialogButtonBox.buttonRole: DialogButtonBox.RejectRole; onClicked: reportDialog.close() }
            LauncherButton {
                text: "Share"; primary: true; DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
                onClicked: { reportDialog.close(); launcher.shareReport() }
            }
        }
    }
    Dialog {
        id: resetDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(400, parent ? parent.width - 24 : 400)
        height: Math.min(210, parent ? parent.height - 24 : 210)
        modal: true
        title: "Reset bindings?"
        contentItem: Label { text: "Restore the default keyboard and controller bindings."; wrapMode: Text.WordWrap; padding: 8 }
        footer: DialogButtonBox {
            LauncherButton { text: "Cancel"; DialogButtonBox.buttonRole: DialogButtonBox.RejectRole; onClicked: resetDialog.close() }
            LauncherButton {
                text: "Reset"; primary: true; DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
                onClicked: { launcher.resetBindings(); resetDialog.close() }
            }
        }
    }
    Dialog {
        id: cacheDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(400, parent ? parent.width - 24 : 400)
        height: Math.min(210, parent ? parent.height - 24 : 210)
        modal: true
        title: "Clear shader cache?"
        contentItem: Label { text: "The game will rebuild the shader cache on the next launch."; wrapMode: Text.WordWrap; padding: 8 }
        footer: DialogButtonBox {
            LauncherButton { text: "Cancel"; DialogButtonBox.buttonRole: DialogButtonBox.RejectRole; onClicked: cacheDialog.close() }
            LauncherButton {
                text: "Clear"; primary: true; DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
                onClicked: { launcher.clearShaderCache(); cacheDialog.close() }
            }
        }
    }
    TouchEditor {
        id: touchEditor
        win: window
    }
    Dialog {
        id: gyroTestDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(520, parent ? parent.width - 20 : 520)
        height: Math.min(500, parent ? parent.height - 20 : 500)
        modal: true
        title: "Gyroscope test"
        onOpened: launcher.startGyroTest()
        onClosed: launcher.stopGyroTest()
        contentItem: ColumnLayout {
            spacing: 10
            Label {
                text: launcher.gyroAvailable ? "Move or rotate your phone to turn the cube." : "Waiting for an Android gyroscope sensor…"
                color: window.uiTextColor
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Canvas {
                id: gyroCube
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 210
                onPaint: {
                    const ctx = getContext("2d");
                    ctx.reset();
                    ctx.fillStyle = "#0e1420";
                    ctx.fillRect(0, 0, width, height);
                    const p = launcher.gyroPitch * Math.PI / 180;
                    const r = launcher.gyroRoll * Math.PI / 180;
                    const base = Math.min(width, height) * 0.27;
                    const raw = [[-1,-1,-1],[1,-1,-1],[1,1,-1],[-1,1,-1],[-1,-1,1],[1,-1,1],[1,1,1],[-1,1,1]];
                    const pts = [];
                    for (let i = 0; i < raw.length; ++i) {
                        let x = raw[i][0], y = raw[i][1], z = raw[i][2];
                        let y1 = y * Math.cos(p) - z * Math.sin(p);
                        let z1 = y * Math.sin(p) + z * Math.cos(p);
                        let x2 = x * Math.cos(r) + z1 * Math.sin(r);
                        let z2 = -x * Math.sin(r) + z1 * Math.cos(r);
                        const perspective = 3.8 / (3.8 + z2 * 0.35);
                        pts.push([width / 2 + x2 * base * perspective, height / 2 + y1 * base * perspective]);
                    }
                    const edges = [[0,1],[1,2],[2,3],[3,0],[4,5],[5,6],[6,7],[7,4],[0,4],[1,5],[2,6],[3,7]];
                    ctx.lineWidth = 4;
                    ctx.lineCap = "round";
                    ctx.strokeStyle = "#b7ee82";
                    for (let i = 0; i < edges.length; ++i) {
                        ctx.beginPath();
                        ctx.moveTo(pts[edges[i][0]][0], pts[edges[i][0]][1]);
                        ctx.lineTo(pts[edges[i][1]][0], pts[edges[i][1]][1]);
                        ctx.stroke();
                    }
                }
                Connections {
                    target: launcher
                    function onGyroChanged() { gyroCube.requestPaint() }
                }
            }
            Label {
                text: launcher.gyroAvailable
                      ? `Pitch ${launcher.gyroPitch.toFixed(1)}°   Roll ${launcher.gyroRoll.toFixed(1)}°`
                      : "This device does not report a gyroscope."
                color: window.uiMutedTextColor
                Layout.fillWidth: true
            }
        }
        footer: DialogButtonBox {
            LauncherButton {
                text: "Close"
                DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
                onClicked: gyroTestDialog.close()
            }
        }
    }
}
