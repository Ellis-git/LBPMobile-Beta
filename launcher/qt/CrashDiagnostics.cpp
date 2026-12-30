#include "CrashDiagnostics.h"

#include <QFile>
#include <QTextStream>

namespace LbppcCrash {

namespace {

struct Cause {
    const char *code;
    const char *key;
    const char *scope; // "session" or "log"
    const char *pattern; // nullptr means no pattern
    QList<uint> codes; // exit codes that also match
    const char *reason;
    const char *step;
};

static const Cause CAUSES[] = {
    {"GC-01", "device_lost", "session", "^(?:STOP: Vulkan device lost|GPUFAULT: device lost|GPU: device lost)", {}, "The graphics card stopped responding, and its driver reset it.", "Update your graphics driver and restart the PC. If it keeps happening, try a lower Resolution."},
    {"GC-02", "gpu_memory", "session", "(?:with error |Result=)ErrorOutOfDeviceMemory|^GPU: video memory full: no (?:memory|room)", {}, "The graphics card ran out of memory.", "Close other programs that use the graphics card, or choose a lower Resolution."},
    {"GC-03", "pc_memory", "session", "^(?:Out of memory|Runtime: cannot commit \\d+ MiB more guest memory|Runtime: cannot create \\d+ MiB of guest memory)|ErrorOutOfHostMemory", {0xC0000017u, 0xC000012Du}, "Your PC ran out of memory.", "Close other programs and start the game again. If it keeps happening, let Windows manage the page file size."},
    {"GC-04", "cpu", "session", "^STOP: unsupported CPU", {}, "This processor can't run the game.", "LBPPC needs an Intel Core of the 4th generation (2013) or newer, or an AMD Ryzen."},
    {"GC-05", "old_driver", "session", nullptr, {0xC0000139u, 0xC0000135u}, "A file the game needs is too old or missing, most often the graphics driver.", "Install the latest driver for your graphics card, restart the PC and start LBPPC again."},
    {"GC-06", "wrong_version", "session", "eboot\\.bin isn't LittleBigPlanet 3 version 1\\.28", {}, "This copy of the game isn't version 1.28.", "Open Set up and choose the 1.28 update folder."},
    {"GC-07", "game_files", "log", "^Game files: .*(FC-(?:0[2-9]|1[0-6]))", {}, "Some of the game's files are missing or damaged ({detail}).", "Open Set up and click Check files. If files are missing, copy the game again from your own PS4 or disc."},
    {"GC-08", "start_memory", "session", "stopped at start: no memory for the game's patches", {}, "The game couldn't set itself up in memory as it started.", "Start it again. If it keeps happening, restart the PC."},
    {"GC-09", "driver_crash", "session", "^Fault: .* at (?:nvoglv64|nvgpucomp64|nvwgf2umx|nvlddmkm|amdvlk64|amdxc64|amdxx64|atiumd\\w*|atidxx64|igvk64|igc64|igxe\\w*|ig\\d+icd64|libnvidia-\\w+|libvulkan_radeon|libvulkan_intel)\\.(?:dll|so)", {}, "The game crashed inside the graphics driver ({detail}).", "Update your graphics driver and restart the PC."},
    {"GC-10", "overlay", "session", "^Fault: .* at (?:RTSSHooks64|GameOverlayRenderer64|DiscordHook64|graphics-hook64|obs-vulkan64|OWClient|ow-graphics-vulkan|MSIAfterburner\\w*|NvCamera\\w*|ReShade64)\\.dll", {}, "The game crashed inside another program's overlay ({detail}).", "Turn off overlays (such as RivaTuner, Discord or recording tools) for LBPPC and start the game again."},
    {"GC-11", "freeze", "session", "^CP watchdog: a wait has lasted", {}, "The game froze before it closed.", "Click Create report and send it to us: it shows where the game was stuck."},
    {"GC-12", "gpu_error", "session", "^STOP: GPU library assertion failed", {}, "The game's graphics hit an error they couldn't recover from.", "Update your graphics driver. If it happens again, click Create report and send it to us."},
    {"GC-13", "unsupported", "session", "^STOP: first unsupported PS4 import", {}, "The game used a PS4 feature LBPPC doesn't support yet.", "Click Create report and send it to us, with what you were doing."},
    {"GC-14", "crash", "session", "^Fault: ", {0xC0000005u, 0xC00000FDu, 0xC0000374u, 0xC0000409u, 0xC000001Du}, "The game crashed.", "Start it again. If it happens again in the same place, click Create report and send it to us."},
};

static const int CAUSE_COUNT = sizeof(CAUSES) / sizeof(CAUSES[0]);

const QRegularExpression EXIT_LINE_RE(QStringLiteral("^Game exited with (0x[0-9A-Fa-f]{8}|SIG[A-Z0-9]+|signal \\d+)\\s*$"), QRegularExpression::MultilineOption);
const QRegularExpression RESTART_LINE_RE(QStringLiteral("Restarting the game \\(settings menu\\)"));
const QRegularExpression QUIT_LINES_RE(QStringLiteral("^(Runtime: Quit Game chosen in the pause menu|.*Window closed by user)"), QRegularExpression::MultilineOption);
const QRegularExpression CLEARED_FREEZE_RE(QStringLiteral("^CP watchdog: the wait reported ended"), QRegularExpression::MultilineOption);
const QRegularExpression NOTABLE_RE(QStringLiteral("^(?:Fault: |STOP: |ERROR: |GPUFAULT: |LBPPC: stopped)"), QRegularExpression::MultilineOption);

static const QSet<uint> OUTSIDE_CODES = {0xC000013Au, 0x40010004u};
static const QSet<QString> OUTSIDE_SIGNALS = {"SIGTERM", "SIGKILL", "SIGINT", "SIGHUP"};
static const uint TASK_MANAGER_CODE = 1;

QString lastSession(const QString &text) {
    int at = text.lastIndexOf(QStringLiteral("Restarting the game (settings menu)"));
    if (at < 0) return text;
    return text.mid(at + QString("Restarting the game (settings menu)").length());
}

uint exitCode(const QString &exitText) {
    if (exitText.startsWith("0x", Qt::CaseInsensitive)) {
        bool ok = false;
        uint v = exitText.toUInt(&ok, 16);
        return ok ? v : 0;
    }
    return 0;
}

} // anon

Diagnosis diagnose(const QString &logText) {
    Diagnosis result;
    if (logText.isEmpty()) return result;

    QStringList exits;
    QRegularExpressionMatchIterator it = EXIT_LINE_RE.globalMatch(logText);
    while (it.hasNext()) exits.append(it.next().captured(1));
    if (exits.isEmpty()) return result;

    QString exitText = exits.last();
    bool isHex = exitText.startsWith("0x", Qt::CaseInsensitive);
    uint number = isHex ? exitCode(exitText) : 0;

    QString session = lastSession(logText);

    if (OUTSIDE_CODES.contains(number) || OUTSIDE_SIGNALS.contains(exitText)) return result;
    if (QUIT_LINES_RE.match(session).hasMatch()) return result;

    for (int i = 0; i < CAUSE_COUNT; ++i) {
        const Cause &c = CAUSES[i];
        const QString &where = (QString(c.scope) == "session") ? session : logText;
        QRegularExpression re;
        if (c.pattern) re = QRegularExpression(QString::fromUtf8(c.pattern), QRegularExpression::MultilineOption | QRegularExpression::CaseInsensitiveOption);
        QRegularExpressionMatch match;
        if (c.pattern) {
            // find last match
            QRegularExpressionMatchIterator mit = re.globalMatch(where);
            while (mit.hasNext()) match = mit.next();
        }
        bool codeMatch = (number != 0) && c.codes.contains(number);
        if ((c.pattern && match.hasMatch()) || codeMatch) {
            // cleared check (freeze)
            if (QString(c.key) == "freeze" && match.hasMatch()) {
                int end = match.capturedStart() + match.capturedLength();
                QString tail = where.mid(end);
                if (CLEARED_FREEZE_RE.match(tail).hasMatch()) {
                    continue; // cleared, skip
                }
            }
            result.found = true;
            result.code = QString::fromUtf8(c.code);
            result.key = QString::fromUtf8(c.key);
            result.reason = QString::fromUtf8(c.reason);
            result.step = QString::fromUtf8(c.step);
            result.exitText = exitText;
            if (match.hasMatch()) {
                result.evidence = where.mid(where.lastIndexOf('\n', match.capturedStart()) + 1).section('\n', 0, 0).trimmed();
                if (match.lastCapturedIndex() >= 1 && !match.captured(1).isEmpty())
                    result.detail = match.captured(1);
            }
            return result;
        }
    }

    // Task Manager: exit 1 with nothing notable
    if (number == TASK_MANAGER_CODE) {
        if (!NOTABLE_RE.match(session).hasMatch()) return result;
    }
    // unknown
    QRegularExpressionMatchIterator mit = NOTABLE_RE.globalMatch(session);
    QRegularExpressionMatch lastMatch;
    while (mit.hasNext()) lastMatch = mit.next();
    result.found = true;
    result.code = "GC-99";
    result.key = "unknown";
    result.reason = "The log doesn't show a known cause.";
    result.step = "Click Create report and send it to us so we can look at it.";
    result.exitText = exitText;
    if (lastMatch.hasMatch()) {
        result.evidence = session.mid(lastMatch.capturedStart()).section('\n', 0, 0).trimmed();
    }
    return result;
}

QString readLog(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return QString();
    QByteArray data = f.readAll();
    f.close();
    // head 256KB + tail 4MB
    const int head = 256 << 10;
    const int tail = 4 << 20;
    QString text;
    if (data.size() <= head + tail) {
        text = QString::fromUtf8(data);
    } else {
        QByteArray start = data.left(head);
        QByteArray end = data.right(tail);
        text = QString::fromUtf8(start) + "\n" + QString::fromUtf8(end);
    }
    return text.replace("\r\n", "\n");
}

} // namespace LbppcCrash