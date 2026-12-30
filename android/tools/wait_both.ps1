$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
$deadline = (Get-Date).AddSeconds(480)
$ok54 = $false; $ok56 = $false
while ((Get-Date) -lt $deadline) {
    if (-not $ok54) {
        $b = (& $adb -s emulator-5554 shell getprop sys.boot_completed 2>$null) -join ''
        if ($b -match '1') { $ok54 = $true; Write-Output 'OLD_5554_BOOT_OK' }
    }
    if (-not $ok56) {
        $b = (& $adb -s emulator-5556 shell getprop sys.boot_completed 2>$null) -join ''
        if ($b -match '1') { $ok56 = $true; Write-Output 'NEW_5556_BOOT_OK' }
    }
    if ($ok54 -and $ok56) { break }
    if (-not (Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue)) { Write-Output 'QEMU_ALL_DIED'; break }
    Start-Sleep -Seconds 5
}
if (-not $ok54) { Write-Output 'OLD_5554_NOT_OK' }
if (-not $ok56) { Write-Output 'NEW_5556_NOT_OK' }
& $adb devices
