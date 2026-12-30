#include "LauncherSettings.h"
#include "runtime_signin.h" /* the lbppc.com browser sign-in shared with the game */
#include "runtime_friends.h" /* the shadNet friends list shared with the game */
#include <algorithm>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QDateTime>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaObject>
#include <QPointer>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QSysInfo>
#include <QTimer>
#include <QtEndian>

#ifdef Q_OS_ANDROID
#include <QJniEnvironment>
#include <QJniObject>
#endif

namespace {
struct Action {
    const char *key, *label, *keys, *pad;
};
const Action actionsList[] = {
    {"cross","Cross","space","cross"}, {"circle","Circle","lshift","circle"},
    {"square","Square","e","square"}, {"triangle","Triangle","v","triangle"},
    {"l1","L1","1","l1"}, {"r1","R1","3","r1"}, {"l2","L2","r","l2"},
    {"r2","R2","f","r2"}, {"l3","L3","z","l3"}, {"r3","R3","q c","r3"},
    {"options","Options","enter","options"}, {"touchpad_left","Touchpad (left)","tab","back"},
    {"touchpad_right","Touchpad (right)","backspace",""},
    {"pad_up","D-pad up","i","pad_up"}, {"pad_down","D-pad down","k","pad_down"},
    {"pad_left","D-pad left","j","pad_left"}, {"pad_right","D-pad right","l","pad_right"},
    {"axis_left_y_minus","Left stick up","w",""}, {"axis_left_y_plus","Left stick down","s",""},
    {"axis_left_x_minus","Left stick left","a",""}, {"axis_left_x_plus","Left stick right","d",""},
    {"axis_right_y_minus","Right stick up","up",""}, {"axis_right_y_plus","Right stick down","down",""},
    {"axis_right_x_minus","Right stick left","left",""}, {"axis_right_x_plus","Right stick right","right",""},
    {"tilt_left","Tilt left","kp4",""}, {"tilt_right","Tilt right","kp6",""},
    {"tilt_forward","Tilt forward","kp8",""}, {"tilt_back","Tilt back","kp2",""},
    {"leftjoystick_halfmode","Walk (half left stick)","",""}
};
struct Diagnostic { const char *key, *env; bool enabled; };
const Diagnostic diagnostics[] = {
    {"frame_stats","BB_FRAME_STATS",true}, {"profile","LBPPC_PROFILE",false},
    {"positions","LBPPC_POS_LOG",false}, {"no_readback","LBPPC_WRITE_FAULT_NO_READBACK",true},
    {"toggles","LBPPC_TOGGLES",false}, {"friends_log","LBPPC_FRIENDS_LOG",false},
    {"async_shaders","BB_ASYNC_PIPELINES",true}, {"disable_smoke","LBPPC_DISABLE_SMOKE",false},
    {"disable_gas","LBPPC_DISABLE_GAS",false}
};
struct IniSwitch { const char *key; bool enabled; };
const IniSwitch switches[] = {
    {"show_fps",false},{"show_frame_times",false},{"show_fps_graph",false},{"show_gpu",false},
    {"show_cpu",false},{"show_ram",false},{"show_latency",false},{"show_vram",false},
    {"show_vram_driver",false},{"show_gpu_3d",false},{"show_upscaling",false},{"show_ram_total",false},
    {"graph_game_frames",true},{"counter_colors",true},{"recording",false},{"record_generated",false},
    {"bug_report",false},{"report_picture",false},{"trophies",true},{"save_chooser",false},
    {"mute_unfocused",false},{"pad_background",true},{"mouse_create",true},{"local_coop",true},
    {"touch_pad",true},{"effect_capture",false}
};
QStringList words(const char *s) { return QString::fromLatin1(s).split(' ', Qt::SkipEmptyParts); }
QStringList keyboardNames()
{
    return words("a b c d e f g h i j k l m n o p q r s t u v w x y z 0 1 2 3 4 5 6 7 8 9 "
                 "f1 f2 f3 f4 f5 f6 f7 f8 f9 f10 f11 f12 escape backspace delete insert home end "
                 "pgup pgdown tab capslock enter lshift rshift lctrl rctrl lalt ralt lmeta rmeta lwin rwin "
                 "space up down left right kp0 kp1 kp2 kp3 kp4 kp5 kp6 kp7 kp8 kp9 kpperiod kpcomma "
                 "kpslash kpasterisk kpminus kpplus kpequals kpenter grave minus equals lbracket rbracket "
                 "backslash semicolon apostrophe comma period slash printscreen scrolllock pausebreak");
}
QStringList padNames()
{
    return words("cross circle square triangle l1 r1 l2 r2 l3 r3 options back pad_up pad_down pad_left "
                 "pad_right lpaddle_high lpaddle_low rpaddle_high rpaddle_low qam axis_left_x_minus "
                 "axis_left_x_plus axis_left_y_minus axis_left_y_plus axis_right_x_minus "
                 "axis_right_x_plus axis_right_y_minus axis_right_y_plus axis_left_x axis_left_y "
                 "axis_right_x axis_right_y");
}
QStringList iniKeys()
{
    QStringList result = words("frame_gen frame_rate_limit upscaling upscaling_quality discord_in_game "
                               "touch_pad_layout touch_pad_opacity touch_pad_scale touch_pad_x touch_pad_y touch_pad_buttons "
                               "gyro_sensitivity menu_style menu_style_seen menu_scale");
    for (const auto &sw : switches) result.append(QString::fromLatin1(sw.key));
    return result;
}
QString iniName(const QString &key) { return key == "frame_rate" ? QStringLiteral("frame_rate_limit") : key; }
QByteArray readFile(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
bool writeFile(const QString &path, const QByteArray &data)
{
    if (!QDir().mkpath(QFileInfo(path).absolutePath())) return false;
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return false;
    f.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    return f.write(data) == data.size() && f.commit();
}
QMap<QString, QString> readIni(const QByteArray &data)
{
    QMap<QString, QString> result;
    for (const auto &raw : data.split('\n')) {
        const QByteArray line = raw.split('#').first().trimmed();
        const int eq = line.indexOf('=');
        if (eq > 0) result[QString::fromUtf8(line.left(eq).trimmed()).toLower()] =
                        QString::fromUtf8(line.mid(eq + 1).trimmed());
    }
    return result;
}
QByteArray updateIni(const QByteArray &original, QMap<QString, QString> values)
{
    QByteArray result;
    auto lines = original.split('\n');
    if (!lines.isEmpty() && lines.last().isEmpty()) lines.removeLast();
    for (const auto &raw : lines) {
        const QByteArray line = raw.trimmed();
        const int eq = line.indexOf('=');
        const QString key = eq > 0 && !line.startsWith('#')
            ? QString::fromUtf8(line.left(eq).trimmed()).toLower() : QString();
        if (values.contains(key)) {
            result += key.toUtf8() + "=" + values.take(key).toUtf8() + "\n";
        } else {
            result += raw + "\n";
        }
    }
    for (auto it = values.cbegin(); it != values.cend(); ++it)
        result += it.key().toUtf8() + "=" + it.value().toUtf8() + "\n";
    return result;
}
void append16(QByteArray &out, quint16 n)
{
    out.append(char(n)); out.append(char(n >> 8));
}
void append32(QByteArray &out, quint32 n)
{
    append16(out, quint16(n)); append16(out, quint16(n >> 16));
}
quint32 crc32(const QByteArray &data)
{
    quint32 crc = 0xffffffffu;
    for (unsigned char byte : data) {
        crc ^= byte;
        for (int bit = 0; bit < 8; ++bit) crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}
QByteArray reportZip(const QMap<QByteArray, QByteArray> &files)
{
    QByteArray zip, central;
    const QDateTime now = QDateTime::currentDateTime();
    const quint16 time = (now.time().hour() << 11) | (now.time().minute() << 5) | (now.time().second() / 2);
    const quint16 date = ((qBound(1980, now.date().year(), 2107) - 1980) << 9) |
                         (now.date().month() << 5) | now.date().day();
    for (auto it = files.cbegin(); it != files.cend(); ++it) {
        const QByteArray &name = it.key(), &data = it.value();
        const quint32 offset = quint32(zip.size()), size = quint32(data.size()), crc = crc32(data);
        append32(zip, 0x04034b50); append16(zip, 20); append16(zip, 0x800); append16(zip, 0);
        append16(zip, time); append16(zip, date); append32(zip, crc); append32(zip, size); append32(zip, size);
        append16(zip, quint16(name.size())); append16(zip, 0); zip += name; zip += data;
        append32(central, 0x02014b50); append16(central, 20); append16(central, 20);
        append16(central, 0x800); append16(central, 0); append16(central, time); append16(central, date);
        append32(central, crc); append32(central, size); append32(central, size);
        append16(central, quint16(name.size())); append16(central, 0); append16(central, 0);
        append16(central, 0); append16(central, 0); append32(central, 0); append32(central, offset);
        central += name;
    }
    const quint32 centralOffset = quint32(zip.size());
    zip += central;
    append32(zip, 0x06054b50); append16(zip, 0); append16(zip, 0);
    append16(zip, quint16(files.size())); append16(zip, quint16(files.size()));
    append32(zip, quint32(central.size())); append32(zip, centralOffset); append16(zip, 0);
    return zip;
}
QJsonObject readObject(const QString &path)
{
    return QJsonDocument::fromJson(readFile(path)).object();
}
QString sfoValue(const QString &path, const QByteArray &wanted)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly) || f.size() > 1024 * 1024) return {};
    const QByteArray data = f.readAll();
    auto u16 = [&](int pos) { return qFromLittleEndian<quint16>(data.constData() + pos); };
    auto u32 = [&](int pos) { return qFromLittleEndian<quint32>(data.constData() + pos); };
    if (data.size() < 20 || data.left(4) != QByteArray("\0PSF", 4)) return {};
    const quint32 keys = u32(8), values = u32(12), count = u32(16);
    if (count > 1024 || 20 + count * 16 > quint32(data.size()) ||
        keys >= quint32(data.size()) || values >= quint32(data.size())) return {};
    for (quint32 i = 0; i < count; ++i) {
        const int pos = 20 + int(i) * 16;
        const quint32 key = keys + u16(pos), offset = u32(pos + 12), len = u32(pos + 4);
        if (key >= quint32(data.size()) || offset > quint32(data.size()) - values ||
            len > quint32(data.size()) - values - offset) continue;
        const int end = data.indexOf('\0', int(key));
        if (end < 0 || data.mid(int(key), end - int(key)) != wanted) continue;
        QByteArray value = data.mid(int(values + offset), int(len));
        const int zero = value.indexOf('\0');
        if (zero >= 0) value.truncate(zero);
        return QString::fromUtf8(value);
    }
    return {};
}
QString systemFolderFor(const QString &root)
{
    if (root.isEmpty()) return {};
    const QDir game(root);
    QStringList candidates = {game.filePath("sce_sys"), game.filePath("Sc0"), game.filePath("sc0"),
                              QDir(root).filePath("../Sc0"), QDir(root).filePath("../sc0")};
    for (const QString &candidate : candidates)
        if (QFileInfo::exists(QDir(candidate).filePath("param.sfo"))) return QDir(candidate).absolutePath();
    return {};
}
bool isGameRoot(const QString &path)
{
    return QFileInfo::exists(QDir(path).filePath("eboot.bin")) ||
           QFileInfo::exists(QDir(path).filePath("sce_sys/param.sfo"));
}
QString findGameRoot(const QString &chosen)
{
    const QDir base(chosen);
    if (!base.exists()) return {};
    if (isGameRoot(base.absolutePath())) return base.absolutePath();
    QStringList found;
    const auto children = base.entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks, QDir::Name);
    for (const QString &child : children) {
        if (child.compare("Sc0", Qt::CaseInsensitive) == 0) continue;
        const QString childPath = base.filePath(child);
        if (isGameRoot(childPath)) {
            found.append(childPath);
            continue;
        }
        const QDir nested(childPath);
        const auto grandchildren = nested.entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks, QDir::Name);
        for (const QString &grandchild : grandchildren) {
            if (grandchild.compare("Sc0", Qt::CaseInsensitive) == 0) continue;
            const QString nestedPath = nested.filePath(grandchild);
            if (isGameRoot(nestedPath)) found.append(nestedPath);
        }
    }
    return found.size() == 1 ? QDir(found.first()).absolutePath() : QString();
}
QString findUpdateRoot(const QString &game)
{
    if (game.isEmpty()) return {};
    QStringList bases = {QDir(game).absolutePath()};
    if (QFileInfo(game).fileName().compare("Image0", Qt::CaseInsensitive) == 0)
        bases.append(QFileInfo(game).dir().absolutePath());
    const QStringList suffixes = {"-UPDATE", "-update", "-Update", "-patch", "-PATCH", "-Patch", "_patch", "_update", "_UPDATE"};
    for (const QString &base : bases) {
        const QFileInfo baseInfo(base);
        for (const QString &suffix : suffixes) {
            const QString candidate = baseInfo.dir().filePath(baseInfo.fileName() + suffix);
            const QString root = findGameRoot(candidate);
            if (!root.isEmpty()) return root;
        }
    }
    return {};
}
QStringList systemFolders(const QString &game, const QString &update = {})
{
    QStringList result;
    auto add = [&result](const QString &root) {
        if (root.isEmpty()) return;
        const QDir dir(root);
        const QStringList candidates = {dir.filePath("sce_sys"), dir.filePath("Sc0"), dir.filePath("sc0"),
                                        QDir(root).filePath("../Sc0"), QDir(root).filePath("../sc0")};
        for (const QString &candidate : candidates) {
            const QString absolute = QDir(candidate).absolutePath();
            if (QFileInfo::exists(QDir(absolute).filePath("param.sfo")) && !result.contains(absolute))
                result.append(absolute);
        }
    };
    add(update);
    add(game);
    return result;
}
QString systemFolder(const QString &game, const QString &update = {})
{
    const QStringList folders = systemFolders(game, update);
    return folders.isEmpty() ? QString() : folders.first();
}
struct DlcFolder { QString root, system, label; };
bool dlcFolder(const QString &folder, DlcFolder *result)
{
    QString root = QDir(folder).filePath("Image0");
    if (!QDir(root).exists()) root = QDir(folder).absolutePath();
    QString system = systemFolder(root);
    if (system.isEmpty()) return false;
    const QString sfo = QDir(system).filePath("param.sfo");
    if (!sfoValue(sfo, "CATEGORY").startsWith("ac")) return false;
    const QString contentId = sfoValue(sfo, "CONTENT_ID");
    const QString titleId = contentId.mid(7, 9);
    const QString label = contentId.section('-', -1);
    if ((titleId != "CUSA00473" && titleId != "CUSA00063" && titleId != "CUSA00762") ||
        !QRegularExpression("^[A-Z0-9]{16}$").match(label).hasMatch()) return false;
    if (result) *result = {root, system, label};
    return true;
}
bool copyTree(const QString &source, const QString &destination, bool skipSc0 = false)
{
    QDirIterator it(source, QDir::Files | QDir::NoSymLinks, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        const QString relative = QDir(source).relativeFilePath(path);
        const QString first = relative.section('/', 0, 0);
        if (skipSc0 && (first.compare("Sc0", Qt::CaseInsensitive) == 0)) continue;
        if (QFileInfo(path).fileName().endsWith(".lbppc-part")) continue;
        const QString targetPath = QDir(destination).filePath(relative);
        if (QFileInfo(targetPath).isFile() && QFileInfo(targetPath).size() == QFileInfo(path).size()) continue;
        if (!QDir().mkpath(QFileInfo(targetPath).absolutePath())) return false;
        QFile input(path);
        QSaveFile output(targetPath);
        if (!input.open(QIODevice::ReadOnly) || !output.open(QIODevice::WriteOnly)) return false;
        QByteArray block(8 * 1024 * 1024, Qt::Uninitialized);
        while (true) {
            const qint64 count = input.read(block.data(), block.size());
            if (count < 0 || (count > 0 && output.write(block.constData(), count) != count)) return false;
            if (count == 0) break;
        }
        if (!output.commit()) return false;
    }
    return true;
}
bool installDlc(const QString &folder, const QString &user, QString *error)
{
    QList<DlcFolder> found;
    DlcFolder direct;
    if (dlcFolder(folder, &direct)) {
        found.append(direct);
    } else {
        const QDir base(folder);
        const auto children = base.entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks, QDir::Name);
        for (const QString &child : children) {
            if (child.compare("Sc0", Qt::CaseInsensitive) == 0 || child.compare("sce_sys", Qt::CaseInsensitive) == 0)
                continue;
            const QString childPath = base.filePath(child);
            DlcFolder candidate;
            if (dlcFolder(childPath, &candidate)) {
                if (std::none_of(found.cbegin(), found.cend(), [&candidate](const DlcFolder &item) { return item.label == candidate.label; }))
                    found.append(candidate);
                continue;
            }
            const QDir nested(childPath);
            for (const QString &grandchild : nested.entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks, QDir::Name)) {
                if (grandchild.compare("Sc0", Qt::CaseInsensitive) == 0 || grandchild.compare("sce_sys", Qt::CaseInsensitive) == 0)
                    continue;
                if (dlcFolder(nested.filePath(grandchild), &candidate) &&
                    std::none_of(found.cbegin(), found.cend(), [&candidate](const DlcFolder &item) { return item.label == candidate.label; }))
                    found.append(candidate);
            }
        }
    }
    if (found.isEmpty()) {
        if (error) *error = QObject::tr("No extracted LittleBigPlanet 3 DLC was found in that folder.");
        return false;
    }
    for (const DlcFolder &dlc : found) {
        const QString destination = QDir(user).filePath("addcont/CUSA00473/" + dlc.label);
        if (!copyTree(dlc.root, destination, true)) {
            if (error) *error = QObject::tr("Could not copy DLC %1 into app storage.").arg(dlc.label);
            return false;
        }
        if (!dlc.system.isEmpty() && QDir::cleanPath(dlc.system) != QDir::cleanPath(QDir(dlc.root).filePath("sce_sys")) &&
            !copyTree(dlc.system, QDir(destination).filePath("sce_sys"))) {
            if (error) *error = QObject::tr("Could not copy the system files for DLC %1.").arg(dlc.label);
            return false;
        }
    }
    return true;
}
#ifdef Q_OS_ANDROID
QPointer<LauncherSettings> instance;
void JNICALL folderCallback(JNIEnv *env, jclass, jint target, jstring path)
{
    QString selected;
    if (path) {
        const jchar *chars = env->GetStringChars(path, nullptr);
        if (chars) {
            selected = QString::fromUtf16(reinterpret_cast<const char16_t *>(chars), env->GetStringLength(path));
            env->ReleaseStringChars(path, chars);
        }
    }
    QMetaObject::invokeMethod(QCoreApplication::instance(), [target, selected] {
        if (instance) instance->folderPicked(target, selected);
    }, Qt::QueuedConnection);
}
QJniObject androidContext() { return QNativeInterface::QAndroidApplication::context(); }
void androidCall(const char *method)
{
    const QJniObject context = androidContext();
    QJniObject::callStaticMethod<void>("com/lbppc/GameBridge", method,
                                       "(Landroid/content/Context;)V", context.object<jobject>());
}
#endif
}

LauncherSettings::LauncherSettings(QObject *parent, const QString &basePath) : QObject(parent), m_base(basePath)
{
#ifdef Q_OS_ANDROID
    instance = this;
    const JNINativeMethod method = {const_cast<char *>("onFolderPicked"),
        const_cast<char *>("(ILjava/lang/String;)V"), reinterpret_cast<void *>(folderCallback)};
    QJniEnvironment env;
    if (!env.registerNativeMethods("com/lbppc/GameBridge", &method, 1))
        m_message = QStringLiteral("Folder picker could not be initialized.");
    const QJniObject context = androidContext();
    if (m_base.isEmpty())
        m_base = QJniObject::callStaticObjectMethod("com/lbppc/GameBridge", "filesDir",
                     "(Landroid/content/Context;)Ljava/lang/String;", context.object<jobject>()).toString();
    if (!QJniObject::callStaticMethod<jboolean>("com/lbppc/GameBridge", "installPreparedFiles",
            "(Landroid/content/Context;)Z", context.object<jobject>()))
        m_message = QStringLiteral("The prepared game files could not be installed from the app package.");
#endif
    if (m_base.isEmpty()) m_base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    load();
    loadBindings();
    /* the lbppc.com session (user/account.json): a stored one signs in again with no browser */
    lbppc_signin_set_base(m_base.toUtf8().constData());
    lbppc_signin_load();
    m_signinPoll = new QTimer(this);
    connect(m_signinPoll, &QTimer::timeout, this, &LauncherSettings::pollSignIn);
    m_signinPoll->start(250);
    /* the friends list (runtime_friends.cpp): a fast poll copies whatever the worker finished, a
       slow tick re-reads it while the tab is open - never while the game runs, shadNet takes one
       sign-in per account */
    m_friendsPoll = new QTimer(this);
    connect(m_friendsPoll, &QTimer::timeout, this, &LauncherSettings::pollFriends);
    m_friendsPoll->start(250);
    m_friendsTick = new QTimer(this);
    connect(m_friendsTick, &QTimer::timeout, this, &LauncherSettings::tickFriends);
    connect(this, &LauncherSettings::accountChanged, this, [this] {
        if (m_friendsSeen) refreshFriends();
    });
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
        if (state != Qt::ApplicationActive) return;
        const bool fromGame = m_friendsHold;
        m_friendsHold = false; /* back from the game: its session is over, the list may sign in */
        if (fromGame && m_friendsSeen) refreshFriends();
    });
}

LauncherSettings::~LauncherSettings()
{
    /* the worker may be mid-connection: stop it before this goes away */
    lbppc_friends_shutdown();
}

void LauncherSettings::load()
{
    const auto defaults = QJsonDocument::fromJson(R"({
      "game":"/data/local/tmp/lbppc/game", "update":"", "dlc":"",
      "prepared":"/data/local/tmp/lbppc/out", "resolution":"1920x1080",
      "display":"fullscreen", "frame_gen":"off", "frame_rate":"60", "language":"auto",
      "upscaling":"off", "upscaling_quality":"quality", "sharpening":"medium",
      "vsync":true, "online":false, "online_name":"", "password":"",
      "server":"play.lbppc.com", "discord":"launcher", "save_file":"Main",
      "beta_notice_seen":false, "touch_pad_layout":"text", "touch_pad_opacity":"80",
      "touch_pad_scale":"100", "touch_pad_x":"0", "touch_pad_y":"0", "touch_pad_buttons":"",
      "gyro_sensitivity":"1", "menu_style":"4", "menu_scale":"100",
      "launcher_theme":"lbp3", "launcher_scale":"100", "launcher_dark_mode":"system", "launcher_button_glow":true,
      "launcher_button_color":"default", "launcher_button_gradient":"none"
    })").object();
    for (auto it = defaults.begin(); it != defaults.end(); ++it) m_values[it.key()] = it.value().toVariant();
    for (const auto &sw : switches) m_values[QString::fromLatin1(sw.key)] = sw.enabled;
    for (const auto &diag : diagnostics) m_values["diag." + QString::fromLatin1(diag.key)] = diag.enabled;
    const QJsonObject json = readObject(m_base + "/user/launcher.json");
    for (auto it = json.begin(); it != json.end(); ++it)
        if (m_values.contains(it.key())) m_values[it.key()] = it.value().toVariant();
#ifdef Q_OS_ANDROID
    const QString bundledPrepared = m_base + "/out";
    const auto hasPrepared = [](const QString &path) {
        return QFileInfo(QDir(path).filePath("boot-linked.bin")).isFile() &&
               QFileInfo(QDir(path).filePath("content.bin")).isFile();
    };
    if (!hasPrepared(m_values.value("prepared").toString()) && hasPrepared(bundledPrepared))
        m_values["prepared"] = bundledPrepared;
#endif
    const QJsonObject diag = json.value("diagnostics").toObject();
    for (auto it = diag.begin(); it != diag.end(); ++it)
        if (m_values.contains("diag." + it.key())) m_values["diag." + it.key()] = it.value().toBool();
    const auto ini = readIni(readFile(m_base + "/lbppc.ini"));
    for (auto it = m_values.begin(); it != m_values.end(); ++it)
        if (ini.contains(iniName(it.key()))) {
            const QString v = ini.value(iniName(it.key()));
            if (it.value().metaType().id() == QMetaType::Bool) it.value() = (v == "1");
            else it.value() = v;
        }
    if (ini.value("discord_in_game") == "1") m_values["discord"] = "game";
    if (!saveNames().contains(value("save_file").toString())) m_values["save_file"] = "Main";
}

QString LauncherSettings::status() const
{
    const QString chosen = value("game").toString();
    const QString game = findGameRoot(chosen);
    if (game.isEmpty()) return chosen.isEmpty() ? tr("Choose your game folder or run Set up.")
                                                : tr("No game folder found here. Choose the folder containing the extracted game, or its Image0 folder.");
    if (!QFileInfo::exists(QDir(game).filePath("eboot.bin")))
        return tr("The selected folder has system files but no eboot.bin. Choose the game files folder.");
    const QString baseSystem = systemFolder(game);
    if (baseSystem.isEmpty()) return tr("Game files found, but param.sfo is missing from sce_sys or Sc0.");
    const QString title = sfoValue(QDir(baseSystem).filePath("param.sfo"), "TITLE_ID");
    const QString version = sfoValue(QDir(baseSystem).filePath("param.sfo"), "APP_VER");
    if (title != "CUSA00473" && title != "CUSA00063")
        return tr("This is not a supported LittleBigPlanet 3 game folder (TITLE_ID %1).").arg(title.isEmpty() ? "?" : title);
    QString update;
    if (version != "01.28") {
        update = findGameRoot(value("update").toString());
        if (update.isEmpty()) update = findUpdateRoot(game);
        const QString updateSystem = systemFolder(update);
        if (update.isEmpty() || updateSystem.isEmpty())
            return tr("Game files found. Choose the complete 1.28 update folder too.");
        const QString updateSfo = QDir(updateSystem).filePath("param.sfo");
        if (sfoValue(updateSfo, "APP_VER") != "01.28" || sfoValue(updateSfo, "TITLE_ID") != title)
            return tr("The selected update is not the matching 1.28 update for this game.");
    }
    const QStringList folders = systemFolders(game, update);
    QStringList missing;
    for (const QString &name : {QStringLiteral("npbind.dat"), QStringLiteral("playgo-chunk.dat")}) {
        bool present = false;
        for (const QString &folder : folders)
            if (QFileInfo::exists(QDir(folder).filePath(name))) { present = true; break; }
        if (!present) missing.append(name);
    }
    const QString state = version == "01.28" ? tr("LittleBigPlanet 3 version 1.28 is ready.")
                                                : tr("LittleBigPlanet 3 with the 1.28 update is ready.");
    return missing.isEmpty() ? state : tr("%1 Missing system files: %2 (online co-op may not work.)").arg(state, missing.join(", "));
}
QString LauncherSettings::gameTitle() const
{
    const QString game = findGameRoot(value("game").toString());
    const QString system = systemFolder(game, findGameRoot(value("update").toString()));
    const QString title = sfoValue(QDir(system).filePath("param.sfo"), "TITLE");
    return title.isEmpty() ? QStringLiteral("LittleBigPlanet 3") : title;
}
QUrl LauncherSettings::banner() const
{
    const QString game = findGameRoot(value("game").toString());
    const QString system = systemFolder(game, findGameRoot(value("update").toString()));
    const QString file = QDir(system).filePath("pic1.png");
    return QFileInfo::exists(file) ? QUrl::fromLocalFile(file) : QUrl();
}
QString LauncherSettings::architecture() const { return QSysInfo::currentCpuArchitecture(); }
QVariantList LauncherSettings::actions() const
{
    QVariantList result;
    for (const auto &a : actionsList)
        result.append(QVariantMap{{"key",QString::fromLatin1(a.key)}, {"label",QString::fromLatin1(a.label)}});
    return result;
}
QStringList LauncherSettings::saveNames() const
{
    QStringList names = {"Main"};
    QDir dir(m_base + "/user/saves");
    const auto entries = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks, QDir::Name | QDir::IgnoreCase);
    const QRegularExpression valid("^[A-Za-z0-9][A-Za-z0-9 _-]{0,23}$");
    for (const auto &name : entries)
        if (valid.match(name).hasMatch() && name.compare("Main", Qt::CaseInsensitive) != 0) names.append(name);
    return names;
}
static bool validSaveName(const QString &name, const QStringList &names, const QString &except = {})
{
    if (!QRegularExpression("^[A-Za-z0-9][A-Za-z0-9 _-]{0,23}$").match(name).hasMatch()) return false;
    const QString lower = name.toLower();
    if (words("con prn aux nul com0 com1 com2 com3 com4 com5 com6 com7 com8 com9 "
              "lpt0 lpt1 lpt2 lpt3 lpt4 lpt5 lpt6 lpt7 lpt8 lpt9").contains(lower)) return false;
    for (const auto &existing : names)
        if (existing.compare(name, Qt::CaseInsensitive) == 0 &&
            existing.compare(except, Qt::CaseInsensitive) != 0) return false;
    return true;
}
bool LauncherSettings::createSave(const QString &input)
{
    const QString name = input.trimmed();
    if (!validSaveName(name, saveNames())) {
        notify(tr("Choose a unique save name of 1–24 letters, digits, spaces, hyphens or underscores."));
        return false;
    }
    if (!QDir().mkpath(m_base + "/user/saves/" + name + "/savedata")) {
        notify(tr("Could not create the save file."));
        return false;
    }
    setValue("save_file", name);
    return true;
}
bool LauncherSettings::renameSave(const QString &input)
{
    const QString old = value("save_file").toString(), name = input.trimmed();
    if (old == "Main" || !saveNames().contains(old) || !validSaveName(name, saveNames(), old)) {
        notify(tr("Choose a valid, unique name for a non-Main save."));
        return false;
    }
    if (old == name) return true;
    QDir saves(m_base + "/user/saves");
    if (!saves.rename(old, name)) { notify(tr("Could not rename the save file.")); return false; }
    setValue("save_file", name);
    return true;
}
bool LauncherSettings::archiveSave()
{
    const QString old = value("save_file").toString();
    if (old == "Main" || !saveNames().contains(old)) return false;
    const QString backups = m_base + "/user/save_backups";
    const QString target = backups + "/deleted-" + old + "-" + QDateTime::currentDateTimeUtc().toString("yyyyMMdd-HHmmsszzz");
    if (!QDir().mkpath(backups) || !QDir().rename(m_base + "/user/saves/" + old, target)) {
        notify(tr("Could not move the save file to backups."));
        return false;
    }
    setValue("save_file", "Main");
    notify(tr("Save file moved to backups."));
    return true;
}
QStringList LauncherSettings::keyboardOptions() const { return keyboardNames(); }
QStringList LauncherSettings::controllerOptions() const { return padNames(); }
QVariant LauncherSettings::value(const QString &key) const { return m_values.value(key); }
void LauncherSettings::touch() { ++m_revision; emit changed(); }
void LauncherSettings::setValue(const QString &key, const QVariant &v)
{
    if (!m_values.contains(key) || m_values.value(key) == v) return;
    m_values[key] = v;
    touch();
}
void LauncherSettings::notify(const QString &message) { m_message = message; touch(); }

/* ---- the lbppc.com sign-in (runtime_signin.c): the browser does the typing, the launcher only
   listens on 127.0.0.1 for the code and exchanges it over HTTPS ---- */

void LauncherSettings::signIn()
{
    if (lbppc_signin_state() == LBPPC_SIGNIN_WAITING) return;
    lbppc_signin_set_base(m_base.toUtf8().constData());
    lbppc_signin_begin([](const char *url, void *) {
        QDesktopServices::openUrl(QUrl(QString::fromUtf8(url)));
    }, nullptr);
    pollSignIn();
}

void LauncherSettings::signOut()
{
    lbppc_signin_sign_out();
    pollSignIn();
}

QString LauncherSettings::accountUser() const
{
    return QString::fromUtf8(lbppc_signin_username());
}

QString LauncherSettings::accountState() const
{
    return QString::fromUtf8(lbppc_signin_status());
}

void LauncherSettings::pollSignIn()
{
    const QString status = QString::fromUtf8(lbppc_signin_status());
    const int state = lbppc_signin_state();
    if (status == m_signinSeen && state == m_signinSeenState) return;
    m_signinSeen = status;
    m_signinSeenState = state;
    emit accountChanged();
}

/* ---- the friends list (runtime_friends.cpp): shadNet's list, the one lbppc_launcher.py's
   FriendsPanel draws - the players who may join this player's game ---- */

/* shadNet's address for the server setting, the twin of writeLaunchFiles' mapping: the official
   server behind TLS, any other server's own host on port 31313 (online_accounts.server_endpoints). */
static QString shadnetAddress(const QString &server)
{
    QString text = server.trimmed();
    while (text.endsWith(QLatin1Char('/'))) text.chop(1);
    const bool official = text.isEmpty() ||
        text.compare(QLatin1String("play.lbppc.com"), Qt::CaseInsensitive) == 0 ||
        text.compare(QLatin1String("https://play.lbppc.com"), Qt::CaseInsensitive) == 0;
    if (official) return QStringLiteral("tls://shadnet.lbppc.com:31313");
    if (!text.contains(QLatin1String("://"))) {
        const QString head = text.section(QLatin1Char(':'), 0, 0);
        const bool local = head == QLatin1String("localhost") || head == QLatin1String("127.0.0.1") ||
            text.contains(QLatin1Char(':'));
        text = (local ? QStringLiteral("http://") : QStringLiteral("https://")) + text;
    }
    QString host = text;
    host.remove(QRegularExpression(QStringLiteral("^https?://")));
    host = host.section(QLatin1Char(':'), 0, 0);
    return host + QStringLiteral(":31313");
}

bool LauncherSettings::friendAccount(QString *server, QString *name, QString *password) const
{
    /* Signed in through lbppc.com: shadNet takes a fresh access token as its password, the way the
       game's BB_SHADNET_PASSWORD does. Refreshing one is an HTTPS call, so it runs here, on the UI
       thread, exactly as Play already asks for it (writeLaunchFiles). */
    if (lbppc_signin_signed_in()) {
        const char *token = lbppc_signin_game_password();
        if (!token || !*token) return false;
        *name = accountUser();
        if (name->isEmpty()) return false;
        *password = QString::fromUtf8(token);
        *server = shadnetAddress(value("server").toString());
        return true;
    }
    const QString user = value("online_name").toString().trimmed();
    const QString pass = value("password").toString();
    if (pass.size() < 8 || !QRegularExpression("^[A-Za-z0-9_-]{3,16}$").match(user).hasMatch())
        return false;
    *server = shadnetAddress(value("server").toString());
    *name = user;
    *password = pass;
    return true;
}

void LauncherSettings::configureFriends()
{
    QString server, name, password;
    if (!friendAccount(&server, &name, &password)) {
        if (!m_friendsAccount.isEmpty()) {
            lbppc_friends_configure("", "", "");
            m_friendsAccount.clear();
        }
        return;
    }
    const QString account = server + QLatin1Char('\n') + name + QLatin1Char('\n') + password;
    if (account == m_friendsAccount) return;
    lbppc_friends_configure(server.toUtf8().constData(), name.toUtf8().constData(),
                            password.toUtf8().constData());
    m_friendsAccount = account;
}

void LauncherSettings::showFriends()
{
    if (!m_friendsSeen) {
        m_friendsSeen = true;
        m_friendsTick->start(60000); /* the Windows list re-reads every minute */
    }
    refreshFriends();
    pollFriends();
}

void LauncherSettings::refreshFriends()
{
    if (!m_friendsSeen || m_friendsHold) return;
    if (QGuiApplication::applicationState() != Qt::ApplicationActive) return;
    configureFriends();
    if (m_friendsAccount.isEmpty()) return;
    lbppc_friends_refresh();
}

void LauncherSettings::addFriend(const QString &name)
{
    const QByteArray target = name.trimmed().toUtf8();
    configureFriends();
    lbppc_friends_change(1, target.constData());
    pollFriends();
}

void LauncherSettings::removeFriend(const QString &name)
{
    const QByteArray target = name.trimmed().toUtf8();
    configureFriends();
    lbppc_friends_change(0, target.constData());
    pollFriends();
}

void LauncherSettings::pollFriends()
{
    const int state = lbppc_friends_state();
    const unsigned version = lbppc_friends_version();
    char text[256];
    lbppc_friends_status(text, sizeof(text));
    const QString status = QString::fromUtf8(text);
    const bool changed = state != m_friendsSeenState || status != m_friendsSeenStatus ||
        version != m_friendsCacheVersion;
    const int previous = m_friendsSeenState;
    m_friendsSeenState = state;
    m_friendsSeenStatus = status;
    if (version != m_friendsCacheVersion) {
        m_friendsCache.clear();
        const int count = lbppc_friends_count();
        for (int i = 0; i < count; ++i) {
            char name[64];
            int section = 0, online = 0;
            if (lbppc_friends_at(i, name, sizeof(name), &section, &online) != 0) continue;
            QVariantMap entry;
            entry.insert(QStringLiteral("name"), QString::fromUtf8(name));
            entry.insert(QStringLiteral("section"),
                         section == LBPPC_FRIENDS_RECEIVED ? QStringLiteral("received")
                         : section == LBPPC_FRIENDS_SENT ? QStringLiteral("sent")
                         : QStringLiteral("friends"));
            entry.insert(QStringLiteral("online"), online != 0);
            m_friendsCache.append(entry);
        }
        m_friendsCacheVersion = version;
    }
    if (state != previous && m_friendsSeen)
        /* a failure is tried again sooner than the minute's tick: the game's own session is still
           on the server for about 75 s after it closes, and answers "signed in already" */
        m_friendsTick->start(state == LBPPC_FRIENDS_ERROR ? 20000 : 60000);
    /* IDLE with an account means a read is still owed (the account just changed, or a worker was
       swapped out mid-flight): ask again - the refresh itself moves the state off IDLE. */
    if (m_friendsSeen && !m_friendsHold && state == LBPPC_FRIENDS_IDLE &&
        !m_friendsAccount.isEmpty())
        refreshFriends();
    if (changed) emit friendsChanged();
}

void LauncherSettings::tickFriends()
{
    /* Play's hold is dropped only while the launcher still has the screen - the game never took
       it. While the game runs the launcher is inactive, and coming back clears the hold instead. */
    if (m_friendsHold && QGuiApplication::applicationState() == Qt::ApplicationActive &&
        m_friendsHoldSince.isValid() && m_friendsHoldSince.hasExpired(10000))
        m_friendsHold = false;
    refreshFriends();
}

QString LauncherSettings::friendsState() const
{
    if (m_friendsAccount.isEmpty()) return QStringLiteral("idle");
    switch (lbppc_friends_state()) {
        case LBPPC_FRIENDS_BUSY: return QStringLiteral("busy");
        case LBPPC_FRIENDS_READY: return QStringLiteral("ready");
        case LBPPC_FRIENDS_ERROR: return QStringLiteral("error");
        default: return QStringLiteral("idle");
    }
}

QString LauncherSettings::friendsStatus() const
{
    if (m_friendsAccount.isEmpty())
        return tr("Create an account or sign in on the Game tab, and your friends show here: "
                  "requests to answer, friends, and requests you sent.");
    char text[256];
    lbppc_friends_status(text, sizeof(text));
    return QString::fromUtf8(text);
}

void LauncherSettings::applyAndroidPerformancePreset()
{
    setValue("resolution", "1280x720");
    setValue("frame_rate", "30");
    setValue("frame_gen", "off");
    setValue("upscaling", "off");
    setValue("sharpening", "off");
    setValue("vsync", true);
    setValue("diag.no_readback", true);
    setValue("diag.async_shaders", true);
    if (save()) notify(tr("Android performance settings saved: 720p, 30 fps."));
}

void LauncherSettings::startGyroTest()
{
#ifdef Q_OS_ANDROID
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([] {
        const QJniObject context = androidContext();
        QJniObject::callStaticMethod<void>("com/lbppc/GyroscopeBridge", "start",
                                          "(Landroid/content/Context;)V", context.object());
    });
    m_gyroRunning = true;
    QTimer::singleShot(0, this, &LauncherSettings::pollGyro);
#else
    m_gyroAvailable = false;
    emit gyroChanged();
#endif
}

void LauncherSettings::pollGyro()
{
#ifdef Q_OS_ANDROID
    if (!m_gyroRunning) return;
    m_gyroAvailable = QJniObject::callStaticMethod<jboolean>("com/lbppc/GyroscopeBridge", "available", "()Z");
    m_gyroPitch = QJniObject::callStaticMethod<jfloat>("com/lbppc/GyroscopeBridge", "pitch", "()F");
    m_gyroRoll = QJniObject::callStaticMethod<jfloat>("com/lbppc/GyroscopeBridge", "roll", "()F");
    emit gyroChanged();
    QTimer::singleShot(33, this, &LauncherSettings::pollGyro);
#endif
}

void LauncherSettings::stopGyroTest()
{
    m_gyroRunning = false;
#ifdef Q_OS_ANDROID
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([] {
        QJniObject::callStaticMethod<void>("com/lbppc/GyroscopeBridge", "stop", "()V");
    });
#endif
}

bool LauncherSettings::save()
{
    const QString jsonPath = m_base + "/user/launcher.json";
    QJsonObject json = readObject(jsonPath);
    const QStringList jsonKeys = words("game update dlc prepared resolution display frame_gen frame_rate language "
        "upscaling upscaling_quality sharpening vsync online online_name password server discord save_file beta_notice_seen "
        "launcher_theme launcher_scale launcher_dark_mode launcher_button_glow "
        "launcher_button_color launcher_button_gradient touch_pad_buttons");
    for (const auto &key : jsonKeys) json.insert(key, QJsonValue::fromVariant(m_values.value(key)));
    json.insert("latency", "off");
    json.insert("discord_presence", value("discord").toString() == "launcher");
    QJsonObject diag = json.value("diagnostics").toObject();
    for (const auto &d : diagnostics) diag.insert(QString::fromLatin1(d.key), value("diag." + QString::fromLatin1(d.key)).toBool());
    json.insert("diagnostics", diag);
    QMap<QString, QString> ini;
    for (const auto &key : iniKeys()) {
        if (key == "frame_rate_limit") ini[key] = value("frame_rate").toString();
        else if (key == "discord_in_game") ini[key] = value("discord").toString() == "game" ? "1" : "0";
        else if (key == "menu_style_seen") ini[key] = "4";
        else {
            const QVariant v = value(key);
            if (v.isValid()) ini[key] = v.metaType().id() == QMetaType::Bool ? (v.toBool() ? "1" : "0") : v.toString();
        }
    }
    const QString iniPath = m_base + "/lbppc.ini";
    if (!writeFile(jsonPath, QJsonDocument(json).toJson()) ||
        !writeFile(iniPath, updateIni(readFile(iniPath), ini)) ||
        ((m_bindingsDirty || !m_bindingsLoaded) && !saveBindings())) {
        notify(tr("Could not save all settings. Check the app's storage permissions."));
        return false;
    }
    notify(tr("Settings saved."));
    return true;
}

void LauncherSettings::defaultBindings()
{
    m_keys.clear();
    m_pads.clear();
    for (const auto &a : actionsList) {
        const QString key = QString::fromLatin1(a.key);
        m_keys[key] = words(a.keys);
        m_pads[key] = words(a.pad);
    }
}
void LauncherSettings::loadBindings()
{
    defaultBindings();
    const QString path = m_base + "/input.ini";
    if (!QFileInfo::exists(path)) return;
    m_bindingsLoaded = true;
    m_keys.clear();
    m_pads.clear();
    const QStringList keys = keyboardNames(), pads = padNames();
    for (const auto &raw : readFile(path).split('\n')) {
        const QByteArray line = raw.split('#').first().trimmed();
        if (line.isEmpty()) continue;
        const int eq = line.indexOf('=');
        const QString key = eq > 0 ? QString::fromUtf8(line.left(eq).trimmed()).toLower() : QString();
        const QString val = eq > 0 ? QString::fromUtf8(line.mid(eq + 1).trimmed()).toLower() : QString();
        bool known = false;
        for (const auto &a : actionsList) if (key == QLatin1String(a.key)) { known = true; break; }
        if (known && keys.contains(val)) m_keys[key].append(val);
        else if (known && pads.contains(val)) m_pads[key].append(val);
        else m_otherInput.append(QString::fromUtf8(line));
    }
}
QString LauncherSettings::binding(const QString &key, bool controller) const
{
    return (controller ? m_pads : m_keys).value(key).join(", ");
}
bool LauncherSettings::setBinding(const QString &key, bool controller, const QString &values)
{
    bool known = false;
    for (const auto &a : actionsList) if (key == QLatin1String(a.key)) { known = true; break; }
    if (!known) return false;
    QStringList list;
    const QStringList allowed = controller ? padNames() : keyboardNames();
    for (const auto &part : values.split(',')) {
        const QString v = part.trimmed().toLower();
        if (v.isEmpty()) continue;
        if (!allowed.contains(v)) { notify(tr("Unknown input: %1").arg(v)); return false; }
        if (!list.contains(v)) list.append(v);
    }
    if (list.size() > (controller ? 2 : 4)) {
        notify(tr("Too many bindings for this action."));
        return false;
    }
    (controller ? m_pads : m_keys)[key] = list;
    m_bindingsDirty = true;
    touch();
    return true;
}
void LauncherSettings::resetBindings() { defaultBindings(); m_bindingsDirty = true; touch(); }
bool LauncherSettings::saveBindings()
{
    const QString path = m_base + "/input.ini";
    if (QFileInfo::exists(path) && !QFileInfo::exists(path + ".bak") && !QFile::copy(path, path + ".bak"))
        return false;
    QByteArray data = "# LBPPC input\n# Keyboard and mouse\n";
    for (const auto &a : actionsList)
        for (const auto &v : m_keys.value(QString::fromLatin1(a.key)))
            data += QByteArray(a.key) + " = " + v.toUtf8() + "\n";
    data += "\n# Controller\n";
    for (const auto &a : actionsList)
        for (const auto &v : m_pads.value(QString::fromLatin1(a.key)))
            data += QByteArray(a.key) + " = " + v.toUtf8() + "\n";
    for (const auto &line : m_otherInput) data += line.toUtf8() + "\n";
    if (!writeFile(path, data)) return false;
    m_bindingsDirty = false;
    m_bindingsLoaded = true;
    return true;
}

bool LauncherSettings::writeLaunchFiles()
{
    const QString prepared = value("prepared").toString();
    const QString user = m_base + "/user";
    const QString game = findGameRoot(value("game").toString());
    QString update = findGameRoot(value("update").toString());
    if (update.isEmpty()) update = findUpdateRoot(game);
    const QString baseSystem = systemFolder(game);
    if (!baseSystem.isEmpty() && sfoValue(QDir(baseSystem).filePath("param.sfo"), "APP_VER") == "01.28")
        update.clear();
    QStringList args = {
        QDir(prepared).filePath("boot-linked.bin"),
        "--content-profile", QDir(prepared).filePath("content.bin"),
        "--app0", game
    };
    if (!update.isEmpty()) args << "--update" << update;
    const QString system = systemFolder(game, update);
    const QString naturalGame = QDir(game).filePath("sce_sys");
    const QString naturalUpdate = update.isEmpty() ? QString() : QDir(update).filePath("sce_sys");
    if (!system.isEmpty() && QDir::cleanPath(system) != QDir::cleanPath(naturalGame) &&
        (naturalUpdate.isEmpty() || QDir::cleanPath(system) != QDir::cleanPath(naturalUpdate)))
        args << "--system" << system;
    args << "--user" << user << "--timeout" << "0";
    QMap<QString, QString> env = {
        {"LBPPC_RENDER_RES",value("resolution").toString()}, {"BB_WINDOW_MODE","fullscreen"},
        {"BB_AUDIO","auto"}, // Explicitly keep Android playback enabled; only BB_AUDIO=none selects the timer sink.
        {"BB_FSR1",value("upscaling").toString() == "fsr1" ? "1" : "0"},
        {"BB_LANGUAGE",value("language").toString() == "auto" ? "1" : value("language").toString()},
        {"BB_RCAS",value("sharpening").toString() == "off" ? "0" : "1"},
        {"BB_LOW_LATENCY","off"}, {"BB_VBLANK_HZ",value("vsync").toBool() ? "60" : "0"},
        {"BB_FPS_LIMIT","-1"}, {"LBPPC_EXACT_MATH","1"}, {"LBPPC_LOW_BASE","0x400000"},
        {"BB_DRAW_PIPE","0"}, {"BB_PREP_WORKERS","0"}, {"LBPPC_LBP_CAMERA","1"},
        {"LBPPC_NO_BUFFER_IMAGE_INVALIDATE","1"}, {"LBPPC_SPU_PRX_BASE","0x16c0000"},
        {"DISABLE_VK_LAYER_VALVE_steam_fossilize_1","1"}, {"HOME",m_base},
        {"TMPDIR",m_base + "/tmp"}, {"BB_GPU_USER_DIR",user}, {"LBP3_GPU_USER_DIR",user},
        {"LBPPC_VOICE_FALLBACK_GUIDS","950644,950642,146710,146712,148502,139972,139973,140031,950646,148504,148191,148506,146717,146719"}
    };
    // At the Android 720p/30 preset, hand draw recording to the renderer worker so the
    // guest command thread can continue while Vulkan records the previous draw packet.
    // Avoid its short busy-spin on phone-class core counts; it wakes on the packet signal.
    if (value("resolution").toString() == "1280x720" && value("frame_rate").toString() == "30") {
        env["LBP3_DRAW_PIPE"] = "1";
        env["LBP3_PIPE_SPIN_US"] = "0";
    }
    const QStringList sharpNames = words("off low medium high max");
    const QStringList sharpValues = words("0 800 250 100 0");
    int sharp = sharpNames.indexOf(value("sharpening").toString());
    if (sharp < 0) sharp = 2;
    env["BB_RCAS_ATTENUATION"] = sharpValues.at(sharp);
    for (const auto &d : diagnostics)
        env[QString::fromLatin1(d.env)] = value("diag." + QString::fromLatin1(d.key)).toBool() ? "1" : "0";
    if (!value("online_name").toString().isEmpty()) env["BB_USER_NAME"] = value("online_name").toString();
    /* Signed in through lbppc.com: the game's online environment comes from the session, the way
       lbppc_launcher.py builds it - shadNet gets a fresh access token as its password and checks
       it with lbppc.com. game_password() refreshes a token with under 15 minutes left (one HTTPS
       call; lbppc_signin_load() keeps it warm in the background). */
    if (lbppc_signin_signed_in()) {
        const char *password = lbppc_signin_game_password();
        if (password) {
            const QString name = accountUser();
            QString server = value("server").toString().trimmed();
            while (server.endsWith(QLatin1Char('/'))) server.chop(1);
            const bool official = server.isEmpty() ||
                server.compare(QStringLiteral("play.lbppc.com"), Qt::CaseInsensitive) == 0 ||
                server.compare(QStringLiteral("https://play.lbppc.com"), Qt::CaseInsensitive) == 0;
            QString shadnetHost;
            if (official) {
                env["LBPPC_SERVER"] = QStringLiteral("https://play.lbppc.com");
                shadnetHost = QStringLiteral("shadnet.lbppc.com");
                env["BB_SHADNET_TLS"] = QStringLiteral("1");
                env["BB_SHADNET_WEBAPI"] = QStringLiteral("https://api.lbppc.com");
            } else {
                /* any other server: its host with shadNet's ports (online_accounts.server_endpoints) */
                QString text = server;
                if (!text.contains(QStringLiteral("://"))) {
                    const QString head = text.section(QLatin1Char(':'), 0, 0);
                    const bool local = head == QLatin1String("localhost") ||
                        head == QLatin1String("127.0.0.1") || text.contains(QLatin1Char(':'));
                    text = (local ? QStringLiteral("http://") : QStringLiteral("https://")) + text;
                }
                env["LBPPC_SERVER"] = text;
                shadnetHost = text;
                shadnetHost.remove(QRegularExpression(QStringLiteral("^https?://")));
                shadnetHost = shadnetHost.section(QLatin1Char(':'), 0, 0);
                env["BB_SHADNET_WEBAPI"] = QStringLiteral("http://%1:31315").arg(shadnetHost);
            }
            env["BB_SHADNET_SERVER"] = QStringLiteral("%1:31313").arg(shadnetHost);
            env["BB_SHADNET_NPID"] = name;
            env["BB_SHADNET_PASSWORD"] = QString::fromUtf8(password);
            /* the name the game shows (the right stick) when no separate online name is set */
            if (!env.contains("BB_USER_NAME")) env["BB_USER_NAME"] = name;
        }
    }
    const QString save = value("save_file").toString();
    if (save != "Main" && saveNames().contains(save)) {
        env["LBPPC_SAVE_DIR"] = user + "/saves/" + save + "/savedata";
        env["LBPPC_SAVE_NAME"] = save;
    }
    const QString edits = QDir(prepared).filePath("file_edits.bin");
    if (QFileInfo::exists(edits)) env["LBPPC_FILE_EDITS"] = edits;
    const QString icon = QDir(prepared).filePath("../logo-128.rgba");
    if (QFileInfo::exists(icon)) env["LBPPC_ICON"] = icon;
    auto safeLine = [](const QString &s) { return !s.contains('\n') && !s.contains('\r'); };
    QByteArray argData, envData;
    for (const auto &arg : args) {
        if (!safeLine(arg)) return false;
        argData += arg.toUtf8() + "\n";
    }
    for (auto it = env.cbegin(); it != env.cend(); ++it) {
        if (!safeLine(it.value())) return false;
        envData += it.key().toUtf8() + "=" + it.value().toUtf8() + "\n";
    }
    return QDir().mkpath(m_base + "/tmp") &&
           writeFile(m_base + "/lbppc.env", envData) &&
           writeFile(m_base + "/lbppc.args", argData);
}

void LauncherSettings::play()
{
#if !defined(Q_OS_ANDROID)
    notify(tr("Play is available in the Android build. Desktop mode previews the launcher."));
    return;
#else
    const QString game = value("game").toString().trimmed();
    const QString gameRoot = findGameRoot(game);
    const QString gameSystem = systemFolder(gameRoot);
    if (gameRoot.isEmpty() || !QFileInfo::exists(QDir(gameRoot).filePath("eboot.bin")) || gameSystem.isEmpty()) {
        notify(status());
        return;
    }
    const QString version = sfoValue(QDir(gameSystem).filePath("param.sfo"), "APP_VER");
    const QString title = sfoValue(QDir(gameSystem).filePath("param.sfo"), "TITLE_ID");
    QString updateRoot;
    if (version != "01.28") {
        updateRoot = findGameRoot(value("update").toString());
        if (updateRoot.isEmpty()) updateRoot = findUpdateRoot(gameRoot);
        const QString updateSystem = systemFolder(updateRoot);
        if (updateRoot.isEmpty() || updateSystem.isEmpty() ||
            sfoValue(QDir(updateSystem).filePath("param.sfo"), "APP_VER") != "01.28" ||
            sfoValue(QDir(updateSystem).filePath("param.sfo"), "TITLE_ID") != title) {
            notify(status());
            return;
        }
    }
    const QDir prepared(value("prepared").toString());
    for (const auto &name : {"boot-linked.bin", "content.bin"}) {
        const QFileInfo file(prepared.filePath(QString::fromLatin1(name)));
        if (!file.isFile() || !file.isReadable()) {
            notify(tr("Missing or unreadable prepared file: %1").arg(file.filePath()));
            return;
        }
    }
    if (!value("dlc").toString().trimmed().isEmpty()) {
        QString error;
        if (!installDlc(value("dlc").toString().trimmed(), m_base + "/user", &error)) {
            notify(error);
            return;
        }
    }
    if (!save() || !writeLaunchFiles()) {
        notify(tr("Could not write the game launch files."));
        return;
    }
    notify(tr("Starting the game…"));
    /* shadNet takes one sign-in per account: the list stops until the launcher has the screen back */
    m_friendsHold = true;
    m_friendsHoldSince.start();
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([] {
        androidCall("launch");
        return QVariant();
    });
#endif
}

void LauncherSettings::chooseFolder(const QString &key)
{
#ifdef Q_OS_ANDROID
    const QStringList targets = words("game update dlc prepared");
    const int target = targets.indexOf(key);
    if (target < 0) return;
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([target] {
        const QJniObject context = androidContext();
        QJniObject::callStaticMethod<void>("com/lbppc/GameBridge", "pickFolder",
            "(Landroid/content/Context;I)V", context.object<jobject>(), jint(target));
        return QVariant();
    });
#else
    Q_UNUSED(key);
    notify(tr("Use the folder dialog to select a folder."));
#endif
}
void LauncherSettings::setFolder(const QString &key, const QUrl &url)
{
    if (words("game update dlc prepared").contains(key) && url.isLocalFile())
        setValue(key, url.toLocalFile());
}
void LauncherSettings::folderPicked(int target, const QString &path)
{
    const QStringList targets = words("game update dlc prepared");
    if (target < 0 || target >= targets.size()) return;
    if (path.isEmpty()) {
        notify(tr("Choose a folder from device storage."));
        return;
    }
    setValue(targets.at(target), path);
    notify(tr("Folder selected. All files access may be needed to read it."));
}
void LauncherSettings::storageSettings()
{
#ifdef Q_OS_ANDROID
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([] {
        androidCall("storageSettings");
        return QVariant();
    });
#else
    notify(tr("Storage permission settings are available on Android."));
#endif
}
void LauncherSettings::openLink(const QUrl &url)
{
    if (!QDesktopServices::openUrl(url)) notify(tr("Could not open the link."));
}
QString LauncherSettings::readLog() const
{
    QFile f(m_base + "/user/game.log");
    if (!f.open(QIODevice::ReadOnly)) return tr("No game log has been recorded yet.");
    if (f.size() > 160000) f.seek(f.size() - 160000);
    return QString::fromUtf8(f.readAll());
}
void LauncherSettings::shareReport()
{
    QJsonObject settings;
    for (const auto &key : words("resolution display frame_gen frame_rate language upscaling upscaling_quality sharpening vsync"))
        settings.insert(key, QJsonValue::fromVariant(value(key)));
    settings.insert("architecture", architecture());
    QJsonObject diag;
    for (const auto &d : diagnostics)
        diag.insert(QString::fromLatin1(d.key), value("diag." + QString::fromLatin1(d.key)).toBool());
    settings.insert("diagnostics", diag);
    QMap<QByteArray, QByteArray> files = {{"settings.json", QJsonDocument(settings).toJson()}};
    QFile log(m_base + "/user/game.log");
    if (log.open(QIODevice::ReadOnly)) {
        if (log.size() > 4 * 1024 * 1024) log.seek(log.size() - 4 * 1024 * 1024);
        files["game.log"] = log.readAll();
    }
    const QString path = m_base + "/out/reports/LBPMobile-" +
        QDateTime::currentDateTimeUtc().toString("yyyyMMdd-HHmmsszzz") + ".zip";
    if (!writeFile(path, reportZip(files))) { notify(tr("Could not create the report.")); return; }
#ifdef Q_OS_ANDROID
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([path] {
        const QJniObject context = androidContext();
        const QJniObject file = QJniObject::fromString(path);
        QJniObject::callStaticMethod<void>("com/lbppc/GameBridge", "share",
            "(Landroid/content/Context;Ljava/lang/String;)V", context.object<jobject>(), file.object<jstring>());
        return QVariant();
    });
    notify(tr("Report created."));
#else
    notify(tr("Report saved to %1").arg(path));
#endif
}
QString LauncherSettings::trophyKey() const
{
    return readObject(m_base + "/keys.json").value("TrophyKeySet").toObject()
        .value("ReleaseTrophyKey").toString();
}
bool LauncherSettings::saveTrophyKey(const QString &key)
{
    QString clean = key;
    clean.remove(QRegularExpression("0[xX]|[\\s,:]"));
    if (!clean.isEmpty() && !QRegularExpression("^[0-9a-fA-F]{32}$").match(clean).hasMatch()) {
        notify(tr("The trophy key must contain 32 hexadecimal digits."));
        return false;
    }
    const QString path = m_base + "/keys.json";
    QJsonObject json = readObject(path), set = json.value("TrophyKeySet").toObject();
    set.insert("ReleaseTrophyKey", clean.toUpper());
    json.insert("TrophyKeySet", set);
    if (!writeFile(path, QJsonDocument(json).toJson())) {
        notify(tr("Could not save the trophy key."));
        return false;
    }
    notify(tr("Trophy key saved."));
    return true;
}

void LauncherSettings::clearShaderCache()
{
    QDir cache(m_base + "/user/cache");
    const QFileInfoList dirs = cache.entryInfoList(QStringList{"CUSA*"},
        QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks);
    bool ok = true;
    for (const auto &dir : dirs) if (!QDir(dir.absoluteFilePath()).removeRecursively()) ok = false;
    notify(!ok ? tr("Some shader cache files could not be removed.")
               : dirs.isEmpty() ? tr("The shader cache is already empty.")
                                : tr("Shader cache cleared. It will be rebuilt on the next launch."));
}
