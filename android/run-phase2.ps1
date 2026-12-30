$ErrorActionPreference = "Continue"
$d = "C:\Users\pc\Desktop\LBPMobile-androidfiles\android"
$emu = "C:\Users\pc\AppData\Local\Android\Sdk\emulator"
$qdir = "$emu\qemu\windows-x86_64"

# 1. extract the exact arm64 concatenated command line from the previous run's log
$line = (Select-String -Path "$d\manual-aarch64-v9-out.log" -Pattern "Concatenated QEMU options:" | Select-Object -Last 1).Line
$cmd = $line -replace '^.*Concatenated QEMU options:\s*', ''
Write-Output "=== extracted command line (first 300 chars) ==="
Write-Output ("  " + $cmd.Substring(0, [Math]::Min(300, $cmd.Length)))

# 2. write a launcher bat that sets the same PATH as launch-aarch64.bat
$bat = "$d\phase2-direct.bat"
@"
@echo off
set "PATH=$qdir;$emu;$emu\lib64;$emu\lib64\qt\lib;$emu\bin64;$emu\lib;%PATH%"
cd /d "$emu"
set "ANDROID_EMULATOR_WAIT_TIME_BEFORE_KILL=86400"
$cmd
echo EXITCODE=%ERRORLEVEL% >> "$d\phase2-direct-status.log"
"@ | Set-Content $bat -Encoding ASCII

# 3. clean old results
Remove-Item "$d\phase2-direct-status.log" -Force -ErrorAction SilentlyContinue
Remove-Item "$d\phase2-direct-out.log" -Force -ErrorAction SilentlyContinue

Write-Output "=== running phase2 directly (150s budget) ==="
$t = Get-Date
cmd /c "`"$bat`" > `"$d\phase2-direct-out.log`" 2>&1"
Write-Output ("returned after {0:N0}s" -f ((Get-Date) - $t).TotalSeconds)
Write-Output "=== status ==="
Get-Content "$d\phase2-direct-status.log" -ErrorAction SilentlyContinue | ForEach-Object { Write-Output "  $_" }
Write-Output "=== out.log lines ==="
$ol = Get-Content "$d\phase2-direct-out.log" -ErrorAction SilentlyContinue
Write-Output ("  count={0}" -f $ol.Count)
Write-Output "=== last 40 lines ==="
$ol | Select-Object -Last 40 | ForEach-Object { Write-Output "  $_" }
