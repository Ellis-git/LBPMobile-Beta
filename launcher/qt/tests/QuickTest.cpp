#include "LauncherSettings.h"
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickStyle>
#include <QTemporaryDir>
#include <QtQuickTest/quicktest.h>

class Setup : public QObject {
    Q_OBJECT
    QTemporaryDir m_dir;
    LauncherSettings *m_settings = nullptr;
public slots:
    void applicationAvailable() {
        QQuickStyle::setStyle("Basic");
        m_settings = new LauncherSettings(this, m_dir.path());
    }
    void qmlEngineAvailable(QQmlEngine *engine) {
        engine->rootContext()->setContextProperty("launcher", m_settings);
    }
};
QUICK_TEST_MAIN_WITH_SETUP(lbppc_launcher, Setup)
#include "QuickTest.moc"
