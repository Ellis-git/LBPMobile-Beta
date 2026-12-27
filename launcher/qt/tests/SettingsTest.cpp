#include "LauncherSettings.h"
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

class SettingsTest : public QObject {
    Q_OBJECT
    static QByteArray read(const QString &path) {
        QFile f(path);
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }
    static void append16(QByteArray &data, quint16 value) {
        data.append(char(value)); data.append(char(value >> 8));
    }
    static void append32(QByteArray &data, quint32 value) {
        append16(data, quint16(value)); append16(data, quint16(value >> 16));
    }
    static QByteArray sfo(const QList<QPair<QByteArray, QByteArray>> &fields) {
        QByteArray keys, values, entries;
        for (const auto &field : fields) {
            const quint16 keyOffset = quint16(keys.size());
            keys += field.first + '\0';
            const quint32 dataOffset = quint32(values.size());
            values += field.second + '\0';
            append16(entries, keyOffset); append16(entries, 0x0204);
            append32(entries, quint32(field.second.size() + 1));
            append32(entries, quint32(field.second.size() + 1)); append32(entries, dataOffset);
        }
        const quint32 keyStart = quint32(20 + entries.size());
        QByteArray result("\0PSF", 4);
        append32(result, 0x101); append32(result, keyStart);
        append32(result, keyStart + quint32(keys.size())); append32(result, quint32(fields.size()));
        result += entries + keys + values;
        return result;
    }
private slots:
    void savesAndReloadsSettings() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        LauncherSettings settings(nullptr, dir.path());
        QCOMPARE(settings.value("resolution").toString(), QString("1920x1080"));
        settings.setValue("resolution", "1280x720");
        settings.setValue("touch_pad", false);
        settings.setValue("diag.positions", true);
        QVERIFY(settings.save());
        LauncherSettings restored(nullptr, dir.path());
        QCOMPARE(restored.value("resolution").toString(), QString("1280x720"));
        QCOMPARE(restored.value("touch_pad").toBool(), false);
        QCOMPARE(restored.value("diag.positions").toBool(), true);
        QVERIFY(read(dir.filePath("lbppc.ini")).contains("touch_pad=0"));
    }
    void preservesInputAndBacksItUp() {
        QTemporaryDir dir;
        const QString path = dir.filePath("input.ini");
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        const QByteArray original = "cross = space\ncross = cross\nmouse_invert_y = on\n";
        QCOMPARE(f.write(original), qint64(original.size()));
        f.close();
        LauncherSettings settings(nullptr, dir.path());
        QCOMPARE(settings.binding("cross", false), QString("space"));
        QCOMPARE(settings.binding("cross", true), QString("cross"));
        QVERIFY(settings.setBinding("cross", false, "a, b"));
        QVERIFY(!settings.setBinding("cross", false, "unknown-key"));
        QVERIFY(settings.save());
        QCOMPARE(read(path + ".bak"), original);
        QVERIFY(read(path).contains("mouse_invert_y = on"));
        LauncherSettings restored(nullptr, dir.path());
        QCOMPARE(restored.binding("cross", false), QString("a, b"));
        QCOMPARE(restored.binding("cross", true), QString("cross"));
    }
    void validatesTrophyKey() {
        QTemporaryDir dir;
        LauncherSettings settings(nullptr, dir.path());
        QVERIFY(!settings.saveTrophyKey("invalid"));
        QVERIFY(settings.saveTrophyKey("00112233445566778899aabbccddeeff"));
        QCOMPARE(settings.trophyKey(), QString("00112233445566778899AABBCCDDEEFF"));
    }
    void managesSaveFilesWithoutDeletingProgress() {
        QTemporaryDir dir;
        LauncherSettings settings(nullptr, dir.path());
        QVERIFY(!settings.createSave("../escape"));
        QVERIFY(settings.createSave("Second"));
        QVERIFY(!settings.createSave("second"));
        QVERIFY(settings.renameSave("Third"));
        QVERIFY(settings.archiveSave());
        QCOMPARE(settings.value("save_file").toString(), QString("Main"));
        QVERIFY(!settings.saveNames().contains("Third"));
        QVERIFY(!QDir(dir.filePath("user/save_backups")).entryList(QDir::Dirs | QDir::NoDotAndDotDot).isEmpty());
    }
    void recognizesImage0AndSeparateSc0SystemFiles() {
        QTemporaryDir dir;
        const QString image = dir.filePath("Dump/Image0");
        const QString sc0 = dir.filePath("Dump/Sc0");
        QVERIFY(QDir().mkpath(image));
        QVERIFY(QDir().mkpath(sc0));
        QFile eboot(QDir(image).filePath("eboot.bin"));
        QVERIFY(eboot.open(QIODevice::WriteOnly));
        QCOMPARE(eboot.write("game"), qint64(4));
        eboot.close();
        QFile param(QDir(sc0).filePath("param.sfo"));
        QVERIFY(param.open(QIODevice::WriteOnly));
        const QByteArray metadata = sfo({{"TITLE_ID", "CUSA00473"}, {"APP_VER", "01.28"},
                                         {"TITLE", "LittleBigPlanet 3"}});
        QCOMPARE(param.write(metadata), qint64(metadata.size()));
        param.close();
        for (const QString &name : {QStringLiteral("npbind.dat"), QStringLiteral("playgo-chunk.dat")}) {
            QFile systemFile(QDir(sc0).filePath(name));
            QVERIFY(systemFile.open(QIODevice::WriteOnly));
            QCOMPARE(systemFile.write("system"), qint64(6));
        }
        LauncherSettings settings(nullptr, dir.path());
        settings.setValue("game", dir.filePath("Dump"));
        QCOMPARE(settings.status(), QString("LittleBigPlanet 3 version 1.28 is ready."));
        QCOMPARE(settings.gameTitle(), QString("LittleBigPlanet 3"));
    }
    void createsReportWithoutCredentials() {
        QTemporaryDir dir;
        LauncherSettings settings(nullptr, dir.path());
        settings.setValue("password", "private-password");
        settings.shareReport();
        const auto reports = QDir(dir.filePath("out/reports")).entryList({"*.zip"}, QDir::Files);
        QCOMPARE(reports.size(), 1);
        const QByteArray zip = read(dir.filePath("out/reports/" + reports.first()));
        QVERIFY(zip.startsWith(QByteArray("PK\x03\x04", 4)));
        QVERIFY(zip.contains("settings.json"));
        QVERIFY(!zip.contains("private-password"));
        QVERIFY(zip.contains(QByteArray("PK\x05\x06", 4)));
    }
};
QTEST_GUILESS_MAIN(SettingsTest)
#include "SettingsTest.moc"
