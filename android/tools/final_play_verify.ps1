$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb -s emulator-5554 shell 'settings put system accelerometer_rotation 0; settings put system user_rotation 0'
Start-Sleep -Seconds 4
& $adb -s emulator-5554 shell screencap -p /data/local/tmp/before_play.png
& $adb -s emulator-5554 pull /data/local/tmp/before_play.png 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\before_play.png' | Out-Null
& $adb -s emulator-5554 shell logcat -c
& $adb -s emulator-5554 shell input tap 87 900
Start-Sleep -Seconds 3
& $adb -s emulator-5554 shell screencap -p /data/local/tmp/after_play2.png
& $adb -s emulator-5554 pull /data/local/tmp/after_play2.png 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\after_play2.png' | Out-Null
Get-FileHash 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\before_play.png','C:\Users\pc\Desktop\LBPMobile-androidfiles\android\after_play2.png' | Select-Object Hash | Format-Table -AutoSize
& $adb -s emulator-5554 shell logcat -d -s LBPMobile:I | Select-Object -Last 6
Write-Output '--- pid / qemu ---'
& $adb -s emulator-5554 shell pidof com.lbpmobile.lbp3
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Select-Object Id
