#!/usr/bin/env bash
set -uo pipefail
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
STAGE=$ROOT/android/move-staging
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
LOG=$ROOT/android/fast_restore.log
: > "$LOG"
say() { echo "$(date) $*" | tee -a "$LOG"; }

say "=== FAST RESTORE START ==="
# Stop only the slow per-file adb push processes. Never delete staged or device data.
for pid in $(powershell.exe -NoProfile -Command "Get-CimInstance Win32_Process -Filter \"Name='adb.exe'\" | Where-Object { \$_.CommandLine -match 'lbppc_tmp|move-staging\\\\LBP3' } | Select-Object -ExpandProperty ProcessId" 2>/dev/null | tr -d '\r'); do
  say "stopping slow push pid=$pid"
  powershell.exe -NoProfile -Command "Stop-Process -Id $pid -Force" >/dev/null 2>&1 || true
done

# A single tar stream is far faster than 7000 separate adb push round-trips.
ln -sfn lbppc_tmp "$STAGE/lbppc"
say "creating one archive (no compression)..."
nice -n 10 tar -chf "$STAGE/all_restore.tar" -C "$STAGE" lbppc LBP3 || { say "TAR_CREATE_FAILED"; exit 1; }
say "archive size: $(du -h "$STAGE/all_restore.tar" | cut -f1)"

say "pushing one file..."
"$ADB" -s emulator-5554 push "$STAGE/all_restore.tar" /data/local/tmp/all_restore.tar || { say "TAR_PUSH_FAILED"; exit 1; }

say "extracting lbppc to /data/local/tmp..."
"$ADB" -s emulator-5554 shell 'tar -xf /data/local/tmp/all_restore.tar -C /data/local/tmp lbppc' || { say "EXTRACT_LBPPC_FAILED"; exit 1; }
say "extracting LBP3 to /storage/emulated/0..."
"$ADB" -s emulator-5554 shell 'tar -xf /data/local/tmp/all_restore.tar -C /storage/emulated/0 LBP3' || { say "EXTRACT_LBP3_FAILED"; exit 1; }

say "verify:"
"$ADB" -s emulator-5554 shell 'du -sh /data/local/tmp/lbppc /storage/emulated/0/LBP3; find /data/local/tmp/lbppc -type f | wc -l; find /storage/emulated/0/LBP3 -type f | wc -l' | tee -a "$LOG"
say "=== FAST RESTORE DONE ==="
