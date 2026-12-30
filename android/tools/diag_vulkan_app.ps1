$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
$s = 'emulator-5554'
Write-Output '--- bundled libs in installed APK ---'
& $adb -s $s shell 'ls -la /data/app/*/lib/x86_64/ 2>/dev/null | head -20'
& $adb -s $s shell am force-stop com.lbpmobile.lbp3
& $adb -s $s shell logcat -c 2>$null | Out-Null
& $adb -s $s shell 'settings put system accelerometer_rotation 0; settings put system user_rotation 0'
Start-Sleep -Seconds 3
& $adb -s $s shell am start -n com.lbpmobile.lbp3/org.libsdl.app.SDLActivity
Start-Sleep -Seconds 12
Write-Output '--- tap Play ---'
& $adb -s $s shell input tap 87 900
Start-Sleep -Seconds 6
Write-Output '--- launcher logcat ---'
& $adb -s $s shell logcat -d -s LBPMobile:I | Select-String -Pattern 'Vulkan|Play|Starting|game_main|returned|tap down' | Select-Object -Last 25
