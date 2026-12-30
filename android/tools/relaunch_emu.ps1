param([int]$BootWaitSec = 300, [switch]$WritableSystem)
$ErrorActionPreference = 'Continue'
$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
$emuDir = 'C:\Users\pc\AppData\Local\Android\Sdk\emulator'
$ws = New-Object -ComObject WScript.Shell

# 1. kill any frozen emulator/qemu
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
Get-Process emulator -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
Start-Sleep -Seconds 2

# 2. move crash reports aside
$rep = 'C:\Users\pc\AppData\Local\Temp\AndroidEmulator\emu-crash-37.1.11.db\reports'
if (Test-Path $rep) {
  $n = Get-ChildItem $rep -File -ErrorAction SilentlyContinue
  if ($n.Count -gt 0) {
    $dst = $rep + '.bak' + (Get-Random)
    Move-Item $rep $dst
    Write-Output ("moved crash reports -> " + $dst)
  }
}

# 3. delete lock files in the AVD
Remove-Item 'C:\Users\pc\.android\avd\LBPPC_x86_64.avd\hardware-qemu.ini.lock' -Recurse -Force -ErrorAction SilentlyContinue
Remove-Item 'C:\Users\pc\.android\avd\LBPPC_x86_64.avd\multiinstance.lock' -Recurse -Force -ErrorAction SilentlyContinue

# 4. start the emulator
$tag = Get-Date -Format 'yyMMdd_HHmm'
$emuArgs = '-avd LBPPC_x86_64 -gpu host -no-metrics -no-boot-anim -no-snapshot-load'
if ($WritableSystem) { $emuArgs += ' -writable-system' }
Start-Process -FilePath (Join-Path $emuDir 'emulator.exe') `
  -ArgumentList $emuArgs `
  -WorkingDirectory $emuDir `
  -RedirectStandardOutput ('C:\Users\pc\Desktop\LBPMobile-androidfiles\android\emulator-out' + $tag + '.log') `
  -RedirectStandardError ('C:\Users\pc\Desktop\LBPMobile-androidfiles\android\emulator-err' + $tag + '.log') `
  -PassThru | Out-Null
Write-Output ("emulator started, tag=" + $tag)
Start-Sleep -Seconds 15

$q = Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Sort-Object StartTime -Descending | Select-Object -First 1
if ($q) { $ws.AppActivate($q.Id) | Out-Null; Write-Output ("qemu pid=" + $q.Id) }

# 5. wait for boot (device may take a while to register)
$deadline = (Get-Date).AddSeconds($BootWaitSec)
$boot = $false
$seen = $false
while ((Get-Date) -lt $deadline) {
  try {
    $b = (& $adb -s emulator-5554 shell getprop sys.boot_completed 2>$null) -join ' '
    if ($b -match '1') { $boot = $true; Write-Output 'BOOT_OK'; break }
  } catch { }
  if (-not (Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue)) { Write-Output 'QEMU_DIED'; break }
  Start-Sleep -Seconds 5
}
if (-not $boot) { Write-Output 'BOOT_TIMEOUT' }
