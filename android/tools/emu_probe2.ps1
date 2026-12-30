$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb -s emulator-5554 shell logcat -c > 'C:\tmp\logclear.txt'
& $adb -s emulator-5554 shell input tap 500 600
Start-Sleep -Seconds 1
Write-Output '--- probe ---'
& $adb -s emulator-5554 shell logcat -d -s LBPMobile:I | Select-String -Pattern 'tap down' | Select-Object -First 2
& $adb -s emulator-5554 shell screencap -p /data/local/tmp/s6.png
& $adb -s emulator-5554 pull /data/local/tmp/s6.png 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\shot_s6.png'
