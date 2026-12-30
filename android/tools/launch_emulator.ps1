# Launch the AVD visibly (normal window) from a detached process.
param([string]$Avd = 'LBPPC_x86_64', [int]$Port = 5554)
$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb.exe'
$emuDir = 'C:\Users\pc\AppData\Local\Android\Sdk\emulator'
$emu = Join-Path $emuDir 'emulator.exe'
& $adb emu kill 2>$null | Out-Null
Get-Process qemu-system-x86_64, emulator -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
Start-Process -FilePath $emu -ArgumentList @('-avd', $Avd, '-gpu', 'host', '-no-metrics', '-no-boot-anim', '-no-snapshot-load', '-port', [string]$Port) -WorkingDirectory $emuDir -WindowStyle Normal | Out-Null
Write-Output ("emulator started: " + $Avd + " port " + $Port)
Start-Sleep -Seconds 3
Get-Process qemu-system-x86_64, emulator -ErrorAction SilentlyContinue | Select-Object Id, ProcessName, StartTime, MainWindowTitle | Format-Table -AutoSize
