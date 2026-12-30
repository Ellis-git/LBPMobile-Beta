$ErrorActionPreference = "Continue"
$emu = "C:\Users\pc\AppData\Local\Android\Sdk\emulator"
$qdir = "$emu\qemu\windows-x86_64"
$d = "C:\Users\pc\Desktop\LBPMobile-androidfiles\android"

$env:PATH = "$qdir;$emu;$emu\lib64;$emu\lib64\qt\lib;$emu\bin64;$emu\lib;$env:PATH"
$env:ANDROID_EMULATOR_WAIT_TIME_BEFORE_KILL = "86400"

# take the exact generated qemu argv and prefix with -qemu so the front-end passes it through
$line = (Select-String -Path "$d\manual-aarch64-v9-out.log" -Pattern "Concatenated QEMU options:" | Select-Object -Last 1).Line
$cmd = $line -replace '^.*Concatenated QEMU options:\s*', ''
# strip the leading exe path; we re-add it followed by -qemu
$exe = "$qdir\qemu-system-aarch64.exe"
if ($cmd.StartsWith($exe)) { $rest = $cmd.Substring($exe.Length).TrimStart() } else { $rest = $cmd }
$full = "`"$exe`" -avd LBPPC_arm64 -qemu $rest"

$bat = "$d\phase2-qemu-flag.bat"
@"
@echo off
set "PATH=$qdir;$emu;$emu\lib64;$emu\lib64\qt\lib;$emu\bin64;$emu\lib;%PATH%"
cd /d "$emu"
set "ANDROID_EMULATOR_WAIT_TIME_BEFORE_KILL=86400"
$full
echo EXITCODE=%ERRORLEVEL% >> "$d\phase2-qemu-flag-status.log"
"@ | Set-Content $bat -Encoding ASCII

Remove-Item "$d\phase2-qemu-flag-status.log","$d\phase2-qemu-flag-out.log" -Force -ErrorAction SilentlyContinue

Write-Output "=== running: <exe> -qemu <generated argv>  (90s budget) ==="
$t = Get-Date
cmd /c "`"$bat`" > `"$d\phase2-qemu-flag-out.log`" 2>&1"
Write-Output ("returned after {0:N0}s" -f ((Get-Date) - $t).TotalSeconds)

Write-Output "=== status ==="
Get-Content "$d\phase2-qemu-flag-status.log" -ErrorAction SilentlyContinue | ForEach-Object { Write-Output "  $_" }

$ol = Get-Content "$d\phase2-qemu-flag-out.log" -ErrorAction SilentlyContinue
Write-Output ("=== out.log lines={0} ===" -f $ol.Count)
Write-Output "=== LAST 50 LINES ==="
$ol | Select-Object -Last 50 | ForEach-Object { Write-Output ("  " + $_.Substring(0,[Math]::Min(260,$_.Length))) }
