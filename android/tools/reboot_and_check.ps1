$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb -s emulator-5554 reboot
Start-Sleep -Seconds 25
& $adb -s emulator-5554 wait-for-device
for ($i = 0; $i -lt 60; $i++) {
    $b = (& $adb -s emulator-5554 shell getprop sys.boot_completed) -join ''
    if ($b -match '1') { Write-Output 'BOOT_OK'; break }
    Start-Sleep -Seconds 5
}
& $adb -s emulator-5554 shell am start -n com.lbpmobile.lbp3/org.libsdl.app.SDLActivity
Start-Sleep -Seconds 14
& $adb -s emulator-5554 shell input tap 655 230
Start-Sleep -Seconds 2
& $adb -s emulator-5554 shell screencap -p /data/local/tmp/page_test3.png
& $adb -s emulator-5554 pull /data/local/tmp/page_test3.png 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\page_test3.png'
Get-FileHash 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\page_test3.png','C:\Users\pc\Desktop\LBPMobile-androidfiles\android\after_play.png' | Select-Object Hash | Format-Table -AutoSize
