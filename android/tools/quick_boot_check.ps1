$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
for ($i = 0; $i -lt 60; $i++) {
    $b = (& $adb -s emulator-5554 shell getprop sys.boot_completed 2>$null) -join ''
    if ($b -match '1') { Write-Output 'BOOT_OK'; break }
    if (-not (Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue)) { Write-Output 'QEMU_DIED'; break }
    Start-Sleep -Seconds 5
}
$b = (& $adb -s emulator-5554 shell getprop sys.boot_completed 2>$null) -join ''
$sdk = (& $adb -s emulator-5554 shell getprop ro.build.version.sdk 2>$null) -join ''
Write-Output ("boot_completed=" + $b + " sdk=" + $sdk)
