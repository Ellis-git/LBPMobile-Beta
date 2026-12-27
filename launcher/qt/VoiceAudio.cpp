#include "VoiceAudio.h"

#include <QFile>
#include <QByteArray>

namespace LbppcVoice {

static bool isId3(const QByteArray &d, int off) {
    // ID3v2.3 or v2.4 header: 'ID3' + version (03 00 or 04 00) + flags + 4 syncsafe size bytes
    if (off + 10 > d.size()) return false;
    if (d[off] != 'I' || d[off+1] != 'D' || d[off+2] != '3') return false;
    unsigned char v = (unsigned char)d[off+3];
    if (v != 3 && v != 4) return false;
    if ((unsigned char)d[off+4] != 0) return false;
    // syncsafe size: each byte < 0x80
    for (int i = 6; i < 10; ++i) if ((unsigned char)d[off+i] & 0x80) return false;
    return true;
}

static bool isMpegFrame(const QByteArray &d, int off) {
    if (off + 4 > d.size()) return false;
    unsigned char b0 = (unsigned char)d[off];
    unsigned char b1 = (unsigned char)d[off+1];
    if (b0 != 0xFF) return false;
    if ((b1 & 0xE0) != 0xE0) return false;
    // layer bits != 00
    int layer = (b1 >> 1) & 0x03;
    if (layer == 0) return false;
    // mpeg version != 01 (reserved)
    int version = (b1 >> 3) & 0x03;
    if (version == 1) return false;
    return true;
}

static bool isFsb(const QByteArray &d) {
    if (d.size() < 4) return false;
    if (d.startsWith("FSB5") || d.startsWith("FSB4")) return true;
    return false;
}

bool isRealAudio(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return false;
    QByteArray d = f.read(64);
    f.close();
    if (d.size() < 4) return false;

    if (isFsb(d)) return true;

    // ID3v2 tag then MPEG frames
    if (isId3(d, 0)) {
        // skip tag: size from bytes 6-9 (syncsafe)
        int size = ((d[6] & 0x7F) << 21) | ((d[7] & 0x7F) << 14) |
                   ((d[8] & 0x7F) << 7) | (d[9] & 0x7F);
        int off = 10 + size;
        // flags byte 5: footer present?
        if (d.size() >= 10 && (d[5] & 0x10)) off += 10;
        // check for MPEG frame after tag (read more if needed)
        QFile f2(path);
        if (!f2.open(QIODevice::ReadOnly)) return false;
        QByteArray all = f2.readAll();
        f2.close();
        if (off < all.size() && isMpegFrame(all, off)) return true;
        return false;
    }

    // raw MPEG frames from first byte
    if (isMpegFrame(d, 0)) return true;

    return false;
}

} // namespace LbppcVoice