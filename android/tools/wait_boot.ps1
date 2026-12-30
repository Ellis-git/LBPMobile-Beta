$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
for ($i = 0; $i -lt 60; $i++) {
    $b = (& $adb -s emulator-5554 shell getprop sys.boot_completed 2>$null) -join ''
    if ($b -match '1') { Write-Output 'BOOT_OK'; break }
    Start-Sleep -Seconds 5
}
& $adb -s emulator-5554 shell getprop sys.boot_completed
