$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb.exe'
$s = 'emulator-5554'
Write-Output '--- reset app and log ---'
& $adb -s $s shell am force-stop com.lbpmobile.lbp3
& $adb -s $s shell logcat -c 2>$null | Out-Null
& $adb -s $s shell 'settings put system accelerometer_rotation 0; settings put system user_rotation 0' 2>$null | Out-Null
Start-Sleep -Seconds 3
Write-Output '--- launch launcher ---'
& $adb -s $s shell am start -n com.lbpmobile.lbp3/org.libsdl.app.SDLActivity
Start-Sleep -Seconds 14
Write-Output '--- tap Play (launcher portrait) ---'
& $adb -s $s shell input tap 87 900
Start-Sleep -Seconds 25
Write-Output '--- LBPMobile log ---'
& $adb -s $s shell logcat -d -s LBPMobile:I | Select-String -Pattern 'Vulkan|Play|Starting|game_main|tap down|pad|hit' | Select-Object -Last 40
Write-Output '--- game.log ---'
& $adb -s $s shell 'ls -l /data/data/com.lbpmobile.lbp3/files/user/game.log 2>&1; tail -n 50 /data/data/com.lbpmobile.lbp3/files/user/game.log 2>&1'
Write-Output '--- process ---'
& $adb -s $s shell 'ps -A | grep com.lbpmobile.lbp3 | head -5'
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Select-Object Id,MainWindowTitle | Format-Table -AutoSize
