$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb -s emulator-5554 shell am force-stop com.lbpmobile.lbp3
& $adb -s emulator-5554 shell 'am force-stop com.google.android.apps.nexuslauncher; am force-stop com.google.android.gms'
& $adb -s emulator-5554 shell 'rm -f /data/data/com.lbpmobile.lbp3/files/user/game.log'
& $adb -s emulator-5554 shell 'settings put system accelerometer_rotation 0; settings put system user_rotation 0'
Start-Sleep -Seconds 4
& $adb -s emulator-5554 shell am start -n com.lbpmobile.lbp3/org.libsdl.app.SDLActivity
Start-Sleep -Seconds 12
& $adb -s emulator-5554 shell logcat -c > 'C:\tmp\logclear.txt'
# Play tab in portrait: design (94.5,984) * scale 0.915 = (86,900)
& $adb -s emulator-5554 shell input tap 87 900
Start-Sleep -Seconds 6
Write-Output '--- launcher log ---'
& $adb -s emulator-5554 shell logcat -d -s LBPMobile:I | Select-String -Pattern 'tap down|Play|game_main|returned' | Select-Object -First 10
Write-Output '--- pid ---'
& $adb -s emulator-5554 shell pidof com.lbpmobile.lbp3
Write-Output '--- qemu alive ---'
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Select-Object Id
