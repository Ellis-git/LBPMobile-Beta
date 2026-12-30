$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb -s emulator-5554 shell input tap 655 236
Start-Sleep -Seconds 2
& $adb -s emulator-5554 shell screencap -p /data/local/tmp/page_test.png
& $adb -s emulator-5554 pull /data/local/tmp/page_test.png 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\page_test.png'
Get-FileHash 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\page_test.png','C:\Users\pc\Desktop\LBPMobile-androidfiles\android\after_play.png' | Select-Object Hash | Format-Table -AutoSize
