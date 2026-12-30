param()
# One detached chain: make sure the AVD is running, wait for boot, then push LBP3
# into the AVD's Download folder. Nothing is copied outside the AVD.
$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb.exe'
$emuDir = 'C:\Users\pc\AppData\Local\Android\Sdk\emulator'
$emu = Join-Path $emuDir 'emulator.exe'
$source = 'D:\LittleBigPlanet 3 - [US] [EN] [1.28]'
$remote = '/storage/emulated/0/Download'
$log = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\push_download.log'
function Say($m) { $m | Out-File -Append $log; Write-Output $m }

Say ("=== START " + (Get-Date) + " ===")

$running = Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue
if (-not $running) {
    Say 'starting emulator'
    Start-Process -FilePath $emu -ArgumentList @('-avd', 'LBPPC_x86_64', '-gpu', 'host', '-no-metrics', '-no-boot-anim', '-no-snapshot-load', '-port', '5554') -WorkingDirectory $emuDir -WindowStyle Normal | Out-Null
}

Say 'waiting for boot'
$deadline = (Get-Date).AddMinutes(40)
$booted = $false
while ((Get-Date) -lt $deadline) {
    if (-not (Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue)) { Say 'QEMU_DIED'; break }
    $b = (& $adb -s emulator-5554 shell getprop sys.boot_completed 2>$null) -join ' '
    if ($b -match '1') { $booted = $true; break }
    Start-Sleep -Seconds 10
}
if (-not $booted) { Say 'BOOT_TIMEOUT'; Say ("=== END " + (Get-Date) + " ==="); exit 1 }
Say ("BOOT_OK " + (Get-Date))

Say 'checking Download folder'
$ls = (& $adb -s emulator-5554 shell "ls $remote" 2>&1) -join ' '
Say ("Download: " + $ls)
if ($ls -match 'Transport endpoint') {
    Say 'storage FUSE broken, rebooting device'
    & $adb -s emulator-5554 reboot
    Start-Sleep -Seconds 20
    while ((Get-Date) -lt $deadline) {
        $b = (& $adb -s emulator-5554 shell getprop sys.boot_completed 2>$null) -join ' '
        if ($b -match '1') { break }
        Start-Sleep -Seconds 10
    }
    Say 'rebooted'
}

Say '--- push ---'
& $adb -s emulator-5554 push "$source\." $remote 2>&1 | ForEach-Object { Say $_ }
Say '--- verify ---'
Say ((& $adb -s emulator-5554 shell "du -sh $remote 2>&1; find $remote -type f 2>/dev/null | wc -l") -join "`n")
Say ("=== END " + (Get-Date) + " ===")
