#include "ShaderListManager.h"

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QDir>
#include <QCryptographicHash>
#include <QStandardPaths>

ShaderListManager::ShaderListManager(QObject *parent)
    : QObject(parent)
{
    if (m_cacheDir.isEmpty()) {
        m_cacheDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/shader-lists");
        QDir().mkpath(m_cacheDir);
    }
}

void ShaderListManager::setBaseUrl(const QString &url) { m_baseUrl = url; }
QString ShaderListManager::baseUrl() const { return m_baseUrl; }

void ShaderListManager::setCacheDir(const QString &dir) {
    m_cacheDir = dir;
    QDir().mkpath(m_cacheDir);
}
QString ShaderListManager::cacheDir() const { return m_cacheDir; }

void ShaderListManager::fetchLatest() {
    emit progress(QStringLiteral("Fetching shader list manifest..."));
    QNetworkAccessManager *nam = new QNetworkAccessManager(this);
    QUrl url(m_baseUrl + QStringLiteral("/list.json"));
    QNetworkReply *reply = nam->get(QNetworkRequest(url));
    connect(reply, &QNetworkReply::finished, this, [this, reply, nam]() {
        reply->deleteLater();
        nam->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit finished(false, reply->errorString());
            return;
        }
        QByteArray manifest = reply->readAll();
        QJsonDocument doc = QJsonDocument::fromJson(manifest);
        if (!doc.isObject()) { emit finished(false, QStringLiteral("bad manifest")); return; }
        QJsonObject obj = doc.object();
        QString sha256 = obj.value("sha256").toString();
        qint64 size = obj.value("size").toVariant().toLongLong();
        QString downloadUrl = obj.value("url").toString();
        if (downloadUrl.isEmpty()) downloadUrl = m_baseUrl + QStringLiteral("/list.bin");

        // download the list itself
        QNetworkAccessManager *nam2 = new QNetworkAccessManager(this);
        QNetworkReply *r2 = nam2->get(QNetworkRequest(QUrl(downloadUrl)));
        connect(r2, &QNetworkReply::finished, this, [this, r2, nam2, sha256, size, manifest]() {
            r2->deleteLater();
            nam2->deleteLater();
            if (r2->error() != QNetworkReply::NoError) { emit finished(false, r2->errorString()); return; }
            QByteArray data = r2->readAll();
            if (size > 0 && data.size() != size) { emit finished(false, QStringLiteral("size mismatch")); return; }
            QByteArray hash = QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex();
            if (!sha256.isEmpty() && hash != sha256.toLatin1()) { emit finished(false, QStringLiteral("sha256 mismatch")); return; }

            // atomic install
            QString tmpBin = m_cacheDir + QStringLiteral("/current.bin.tmp");
            QString tmpJson = m_cacheDir + QStringLiteral("/current.json.tmp");
            QFile fb(tmpBin); if (fb.open(QIODevice::WriteOnly)) { fb.write(data); fb.close(); }
            QFile fj(tmpJson); if (fj.open(QIODevice::WriteOnly)) { fj.write(manifest); fj.close(); }
            QFile::remove(m_cacheDir + QStringLiteral("/current.bin"));
            QFile::remove(m_cacheDir + QStringLiteral("/current.json"));
            QFile::rename(tmpBin, m_cacheDir + QStringLiteral("/current.bin"));
            QFile::rename(tmpJson, m_cacheDir + QStringLiteral("/current.json"));
            emit finished(true, QStringLiteral("installed"));
        });
    });
}