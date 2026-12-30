$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb -s emulator-5556 shell am force-stop com.lbpmobile.lbp3
& $adb -s emulator-5556 shell 'rm -f /data/data/com.lbpmobile.lbp3/files/user/game.log'
& $adb -s emulator-5556 shell 'settings put system accelerometer_rotation 0; settings put system user_rotation 0'
Start-Sleep -Seconds 4
& $adb -s emulator-5556 shell am start -n com.lbpmobile.lbp3/org.libsdl.app.SDLActivity
Start-Sleep -Seconds 14
& $adb -s emulator-5556 shell logcat -c > 'C:\tmp\logclear.txt'
# Play tab in portrait: design (94.5, 984) * scale 0.915 = (87, 900)
& $adb -s emulator-5556 shell input tap 87 900
Start-Sleep -Seconds 6
Write-Output '--- launcher log ---'
& $adb -s emulator-5556 shell logcat -d -s LBPMobile:I | Select-String -Pattern 'tap down|Play|Starting|game_main|returned|Vulkan' | Select-Object -First 14
Write-Output '--- pid / qemu ---'
& $adb -s emulator-5556 shell pidof com.lbpmobile.lbp3
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Select-Object Id
Write-Output '--- game.log tail ---'
& $adb -s emulator-5556 shell 'run-as com.lbpmobile.lbp3 cat files/user/game.log' 2>&1 | Select-Object -Last 25
