$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb -s emulator-5554 shell logcat -d -s LBPMobile:I > 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\log_lbpmobile.txt' 2>&1
& $adb -s emulator-5554 shell screencap -p /data/local/tmp/s2.png
& $adb -s emulator-5554 pull /data/local/tmp/s2.png 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\shot_playtest.png'
Write-Output 'dump done'
