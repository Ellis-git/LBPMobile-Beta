param([int]$BootWaitSec = 420)
# Relaunch ONLY the old API-31 AVD (never touches other emulator instances).
$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
$emuDir = 'C:\Users\pc\AppData\Local\Android\Sdk\emulator'
$ws = New-Object -ComObject WScript.Shell
$tag = Get-Date -Format 'yyMMdd_HHmm'
Start-Process -FilePath (Join-Path $emuDir 'emulator.exe') `
  -ArgumentList '-avd LBPPC_x86_64 -gpu host -no-metrics -no-boot-anim -no-snapshot-load -port 5554' `
  -WorkingDirectory $emuDir `
  -RedirectStandardOutput "C:\Users\pc\Desktop\LBPMobile-androidfiles\android\emulator-out${tag}_5554.log" `
  -RedirectStandardError "C:\Users\pc\Desktop\LBPMobile-androidfiles\android\emulator-err${tag}_5554.log" | Out-Null
Write-Output 'old AVD launching on 5554'
Start-Sleep -Seconds 15
$q = Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Sort-Object StartTime -Descending | Select-Object -First 1
if ($q) { $ws.AppActivate($q.Id) | Out-Null }
$deadline = (Get-Date).AddSeconds($BootWaitSec)
$boot = $false
while ((Get-Date) -lt $deadline) {
    try {
        $b = (& $adb -s emulator-5554 shell getprop sys.boot_completed 2>$null) -join ' '
        if ($b -match '1') { $boot = $true; Write-Output 'BOOT_OK'; break }
    } catch { }
    Start-Sleep -Seconds 5
}
if (-not $boot) { Write-Output 'BOOT_TIMEOUT' }
