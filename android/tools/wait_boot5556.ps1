$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
for ($i = 0; $i -lt 90; $i++) {
    $b = (& $adb -s emulator-5556 shell getprop sys.boot_completed 2>$null) -join ''
    if ($b -match '1') { Write-Output 'BOOT_OK'; break }
    if (-not (Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue)) { Write-Output 'QEMU_DIED'; break }
    Start-Sleep -Seconds 5
}
& $adb devices
