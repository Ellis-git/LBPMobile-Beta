import QtQuick
import QtQuick.Controls
import QtQuick.Effects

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
        id: buttonBg
        radius: 7
        // A button is either a flat colour or a gradient, never both at once (the Appearance tab
        // resets the other setting); while a gradient is chosen it wins over the flat colour.
        property bool gradientOn: button.enabled
            && ApplicationWindow.window && ApplicationWindow.window.uiGradientActive
        color: !button.enabled
               ? (ApplicationWindow.window && ApplicationWindow.window.uiDark ? "#2a3140" : "#c3cad6")
               : buttonBg.gradientOn ? "transparent"
               : button.down ? "#17a886"
               : button.primary ? "#43ecc6"
               : (ApplicationWindow.window ? ApplicationWindow.window.uiButtonColor : "#2fe0b8")
        gradient: gradientOn ? buttonGradient : null
        Gradient {
            id: buttonGradient
            GradientStop {
                position: 0.0
                color: ApplicationWindow.window ? ApplicationWindow.window.uiGradientFrom : "#43ecc6"
            }
            GradientStop {
                position: 1.0
                color: ApplicationWindow.window ? ApplicationWindow.window.uiGradientTo : "#0e9e8a"
            }
        }
        border.color: button.activeFocus
            ? (ApplicationWindow.window ? ApplicationWindow.window.uiTextColor : "#e6eaf2") : "transparent"
        // Grass-cyan aura: a soft glow around every enabled button. MultiEffect in this Qt build
        // exposes only shadow*, so the aura is a centred, oversized, blurred shadow in the accent
        // colour (offset 0 + scale > 1 + blur = a halo, i.e. a glow). It follows the button colour.
        layer.enabled: button.enabled && (ApplicationWindow.window ? ApplicationWindow.window.uiGlow : true)
        layer.effect: MultiEffect {
            shadowEnabled: true
            shadowColor: !ApplicationWindow.window ? "#2fe0b8"
                : ApplicationWindow.window.uiGradientActive ? ApplicationWindow.window.uiGradientFrom
                : ApplicationWindow.window.uiButtonColor
            shadowOpacity: button.primary ? 0.95 : 0.7
            shadowBlur: button.primary ? 0.75 : 0.6
            shadowScale: button.primary ? 1.22 : 1.14
            shadowHorizontalOffset: 0
            shadowVerticalOffset: 0
        }
    }
}
