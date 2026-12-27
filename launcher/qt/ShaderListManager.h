#pragma once

#include <QObject>
#include <QString>

// Reimplements the 0.2.1 shader list precompilation: fetch a published shader
// list from the list server, verify its SHA-256 and size against the manifest,
// validate it with the same checks as every list, and store it atomically under
// user/shader-lists/current.bin + current.json. The game uses the first list
// that is for its build and passes its own checks.
class ShaderListManager : public QObject {
    Q_OBJECT
public:
    explicit ShaderListManager(QObject *parent = nullptr);

    // Base URL of the list server (default http://lbppc.com/shaders/v1).
    void setBaseUrl(const QString &url);
    QString baseUrl() const;

    // Cache directory (default: <user>/shader-lists).
    void setCacheDir(const QString &dir);
    QString cacheDir() const;

    // Trigger a fetch+verify+install in the background. Emits finished() when done.
    void fetchLatest();

signals:
    void finished(bool ok, const QString &message);
    void progress(const QString &status);

private:
    QString m_baseUrl = QStringLiteral("http://lbppc.com/shaders/v1");
    QString m_cacheDir;
};