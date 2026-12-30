$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb -s emulator-5554 shell am force-stop com.lbpmobile.lbp3
Start-Sleep -Seconds 2
& $adb -s emulator-5554 shell am start -n com.lbpmobile.lbp3/org.libsdl.app.SDLActivity
Start-Sleep -Seconds 12
& $adb -s emulator-5554 shell input tap 655 236
Start-Sleep -Seconds 2
& $adb -s emulator-5554 shell screencap -p /data/local/tmp/page_test2.png
& $adb -s emulator-5554 pull /data/local/tmp/page_test2.png 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\page_test2.png'
Get-FileHash 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\page_test2.png','C:\Users\pc\Desktop\LBPMobile-androidfiles\android\after_play.png' | Select-Object Hash | Format-Table -AutoSize
& $adb -s emulator-5554 shell logcat -d -s LBPMobile:I | Select-Object -Last 6
