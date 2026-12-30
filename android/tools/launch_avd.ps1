param(
    [string]$Avd = 'LBPPC_x86_64_16',
    [int]$Port = 5556,
    [int]$BootWaitSec = 420,
    [switch]$WritableSystem
)
$ErrorActionPreference = 'Continue'
$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
$emuDir = 'C:\Users\pc\AppData\Local\Android\Sdk\emulator'
$ws = New-Object -ComObject WScript.Shell
$serial = "emulator-$Port"
$tag = Get-Date -Format 'yyMMdd_HHmm'
$emuArgs = "-avd $Avd -gpu host -no-metrics -no-boot-anim -no-snapshot-load -port $Port"
if ($WritableSystem) { $emuArgs += ' -writable-system' }
Start-Process -FilePath (Join-Path $emuDir 'emulator.exe') -ArgumentList $emuArgs -WorkingDirectory $emuDir `
  -RedirectStandardOutput "C:\Users\pc\Desktop\LBPMobile-androidfiles\android\emulator-out${tag}_$Port.log" `
  -RedirectStandardError "C:\Users\pc\Desktop\LBPMobile-androidfiles\android\emulator-err${tag}_$Port.log" | Out-Null
Write-Output "launched $Avd on $serial"
Start-Sleep -Seconds 15
$q = Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Sort-Object StartTime -Descending | Select-Object -First 1
if ($q) { $ws.AppActivate($q.Id) | Out-Null }
$deadline = (Get-Date).AddSeconds($BootWaitSec)
$boot = $false
while ((Get-Date) -lt $deadline) {
    try {
        $b = (& $adb -s $serial shell getprop sys.boot_completed 2>$null) -join ' '
        if ($b -match '1') { $boot = $true; Write-Output 'BOOT_OK'; break }
    } catch { }
    if (-not (Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue)) { Write-Output 'QEMU_DIED'; break }
    Start-Sleep -Seconds 5
}
if (-not $boot) { Write-Output 'BOOT_TIMEOUT' }
