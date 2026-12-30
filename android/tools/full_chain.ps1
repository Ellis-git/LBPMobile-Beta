param()
# Full chain: LBP3 data push + reboot + Vulkan fix verification
# One detached job - nothing outside AVD
$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb.exe'
$emuDir = 'C:\Users\pc\AppData\Local\Android\Sdk\emulator'
$emu = Join-Path $emuDir 'emulator.exe'
$source = 'D:\LittleBigPlanet 3 - [US] [EN] [1.28]'
$remoteRoot = '/data/media/0/Download'
$log = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\chain.log'
function Say($m) { $m | Out-File -Append $log; Write-Output $m }

# Remove old LBP3 data if any
Say '=== REMOVING OLD DATA ==='
& $adb -s emulator-5554 shell 'rm -rf /data/media/0/Download /data/local/tmp/lbppc'
& $adb -s emulator-5554 shell 'ls /data/local/tmp'

Say '=== START EMULATOR IF NEEDED ==='
$running = Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue
if (-not $running) {
    Say 'starting emulator'
    Start-Process -FilePath $emu -ArgumentList @('-avd', 'LBPPC_x86_64', '-gpu', 'host', '-no-metrics', '-no-boot-anim', '-no-snapshot-load', '-port', '5554') -WorkingDirectory $emuDir -WindowStyle Normal | Out-Null
}

Say 'waiting for boot'
$deadline = (Get-Date).AddMinutes(40)
$booted = $false
while ((Get-Date) -lt $deadline) {
    $b = (& $adb -s emulator-5554 shell getprop sys.boot_completed 2>$null) -join ' '
    if ($b -match '1') { $booted = $true; break }
    if (-not (Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue)) { Say 'QEMU_DIED'; break }
    Start-Sleep -Seconds 10
}
if (-not $booted) { Say 'BOOT_TIMEOUT'; Say ('=== END ' + (Get-Date) + ' ==='); exit 1 }
Say ('BOOT_OK ' + (Get-Date))

Say 'checking /data/media/0 status'
$storage = (& $adb -s emulator-5554 shell 'df -h /data/media/0 2>&1' 2>$null) -join ' '
Say ("storage: " + $storage)

Say '=== PUSH LBP3 TO /data/media/0/Download ==='
& $adb -s emulator-5554 push "$source\." $remoteRoot 2>&1 | ForEach-Object { Say $_ }

Say '--- verify file count ---'
$fileCount = (& $adb -s emulator-5554 shell 'find /data/media/0/Download -type f 2>/dev/null | wc -l' 2>$null) -join ''
Say ("files on device: " + $fileCount)

Say 'rebooting AVD to fix storage mount'
& $adb -s emulator-5554 reboot
Start-Sleep -Seconds 25

Say 'waiting for reboot'
$rb = $false
while ((Get-Date) -lt $deadline) {
    $b = (& $adb -s emulator-5554 shell getprop sys.boot_completed 2>$null) -join ' '
    if ($b -match '1') { $rb = $true; break }
    if (-not (Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue)) { Say 'QEMU_DIED during reboot'; break }
    Start-Sleep -Seconds 10
}
if (-not $rb) { Say 'REBOOT_TIMEOUT'; Say ('=== END ' + (Get-Date) + ' ==='); exit 1 }
Say ('REBOOT_OK ' + (Get-Date))

Say 'post-reboot verify'
$fileCount2 = (& $adb -s emulator-5554 shell 'find /data/media/0/Download -type f 2>/dev/null | wc -l' 2>$null) -join ''
Say ("files after reboot: " + $fileCount2)

Say 'verify Vulkan check from earlier build'
# The libmain.so with Vulkan fix was already installed; just check the app log
& $adb -s emulator-5554 shell 'logcat -d -s LBPMobile:I | head -5'

Say ('=== END ' + (Get-Date) + ' ===')
