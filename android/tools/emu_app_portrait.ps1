param([int]$WaitSec = 25)
$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb -s emulator-5554 shell am force-stop com.lbpmobile.lbp3
& $adb -s emulator-5554 shell 'am force-stop com.google.android.apps.nexuslauncher; am force-stop com.google.android.gms; echo 3 > /proc/sys/vm/drop_caches' 2>&1 | Out-Null
& $adb -s emulator-5554 shell am start -n com.lbpmobile.lbp3/org.libsdl.app.SDLActivity
Start-Sleep -Seconds 10
Write-Output '--- logcat LBPMobile:I ---'
& $adb -s emulator-5554 shell logcat -d -s LBPMobile:I | Select-String -Pattern 'layout tab|launcher starting|error|Error|Critical|Warning' | Select-Object -First 40
Write-Output '--- pid ---'
& $adb -s emulator-5554 shell pidof com.lbpmobile.lbp3
Write-Output '--- screenshot ---'
& $adb -s emulator-5554 shell screencap -p /data/local/tmp/s5.png
& $adb -s emulator-5554 pull /data/local/tmp/s5.png 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\shot_s5.png'
