$ErrorActionPreference = "Continue"
$emu = "C:\Users\pc\AppData\Local\Android\Sdk\emulator"
$qdir = "$emu\qemu\windows-x86_64"
$d = "C:\Users\pc\Desktop\LBPMobile-androidfiles\android"

# rebuild the exact working command line from the last successful (180s) run
$line = (Select-String -Path "$d\manual-aarch64-v9-out.log" -Pattern "Concatenated QEMU options:" | Select-Object -Last 1).Line
$cmd = $line -replace '^.*Concatenated QEMU options:\s*', ''
$exe = "$qdir\qemu-system-aarch64.exe"
if ($cmd.StartsWith($exe)) { $rest = $cmd.Substring($exe.Length).TrimStart() } else { $rest = $cmd }

$bat = "$d\launch-arm64-qemu.bat"
@"
@echo off
set "PATH=$qdir;$emu;$emu\lib64;$emu\lib64\qt\lib;$emu\bin64;$emu\lib;%PATH%"
cd /d "$emu"
set "ANDROID_EMULATOR_WAIT_TIME_BEFORE_KILL=86400"
echo START %DATE% %TIME% > "$d\arm64-qemu-status.log"
"$exe" -avd LBPPC_arm64 -qemu $rest > "$d\arm64-qemu-out.log" 2> "$d\arm64-qemu-err.log"
echo EXITCODE=%ERRORLEVEL% %TIME% >> "$d\arm64-qemu-status.log"
"@ | Set-Content $bat -Encoding ASCII

Write-Output "=== bat written ==="
Get-Content $bat | Select-Object -First 6 | ForEach-Object { Write-Output ("  " + $_.Substring(0,[Math]::Min(200,$_.Length))) }

# remove any previous instance of the task, then create + start it
schtasks /Delete /TN "LBPPC_arm64_boot" /F 2>&1 | Out-Null
schtasks /Create /TN "LBPPC_arm64_boot" /TR "`"$bat`"" /SC ONCE /ST 00:00 /RL LIMITED /F 2>&1 | ForEach-Object { Write-Output "  $_" }
schtasks /Run /TN "LBPPC_arm64_boot" 2>&1 | ForEach-Object { Write-Output "  $_" }

Start-Sleep -Seconds 5
Write-Output "=== process check after 5s ==="
Get-Process qemu-system-aarch64,netsimd -ErrorAction SilentlyContinue |
  Select-Object Id,ProcessName,@{n='CPU_s';e={[math]::Round($_.CPU,1)}},@{n='WS_MB';e={[math]::Round($_.WorkingSet64/1MB)}} |
  Format-Table -AutoSize
Write-Output "=== status log ==="
Get-Content "$d\arm64-qemu-status.log" -ErrorAction SilentlyContinue | ForEach-Object { Write-Output "  $_" }
