#include "LauncherSettings.h"
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#ifdef Q_OS_ANDROID
#include <QQuickWindow>
#include <QSGRendererInterface>
#endif

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
#ifdef Q_OS_ANDROID
    // Keep the launcher on GLES while the game uses its own Vulkan device.
    QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);
#endif
    QCoreApplication::setOrganizationName("LBPPC");
    QCoreApplication::setApplicationName("LBPMobile");
    QQuickStyle::setStyle("Basic");
    LauncherSettings settings;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("launcher", &settings);
    engine.loadFromModule("LBPPC.Launcher", "Main");
    if (engine.rootObjects().isEmpty()) return 1;
    return app.exec();
}
