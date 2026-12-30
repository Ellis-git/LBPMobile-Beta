$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb -s emulator-5554 shell input tap 728 194
Start-Sleep -Seconds 2
& $adb -s emulator-5554 shell screencap -p /data/local/tmp/debug_page.png
& $adb -s emulator-5554 pull /data/local/tmp/debug_page.png 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\debug_page.png'
