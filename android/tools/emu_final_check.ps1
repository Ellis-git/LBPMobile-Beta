$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb -s emulator-5554 shell am force-stop com.lbpmobile.lbp3
& $adb -s emulator-5554 shell 'settings put system accelerometer_rotation 0; settings put system user_rotation 0'
Start-Sleep -Seconds 3
& $adb -s emulator-5554 shell am start -n com.lbpmobile.lbp3/org.libsdl.app.SDLActivity
Start-Sleep -Seconds 14
Write-Output '--- menu screenshot ---'
& $adb -s emulator-5554 shell screencap -p /data/local/tmp/menu_now.png
& $adb -s emulator-5554 pull /data/local/tmp/menu_now.png 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\menu_now.png'
& $adb -s emulator-5554 shell logcat -c > 'C:\tmp\logclear.txt'
Write-Output '--- tap Play ---'
& $adb -s emulator-5554 shell input tap 87 900
Start-Sleep -Seconds 4
& $adb -s emulator-5554 shell logcat -d -s LBPMobile:I | Select-String -Pattern 'tap down|Play|Vulkan|game_main' | Select-Object -First 12
Write-Output '--- pid (expect alive, game not started) ---'
& $adb -s emulator-5554 shell pidof com.lbpmobile.lbp3
Write-Output '--- screenshot after ---'
& $adb -s emulator-5554 shell screencap -p /data/local/tmp/after_play.png
& $adb -s emulator-5554 pull /data/local/tmp/after_play.png 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\after_play.png'
