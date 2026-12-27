#pragma once

#include <QString>

namespace LbppcVoice {

// Returns true if the file's content parses as real audio per 0.2.1 voice_audio.py:
// - MP3: ID3v2 tag (v2.3/v2.4) then MPEG frames, or raw MPEG frames from first byte
// - FSB4/FSB5 FMOD sound bank
bool isRealAudio(const QString &path);

} // namespace LbppcVoice