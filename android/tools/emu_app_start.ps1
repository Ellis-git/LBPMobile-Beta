param([int]$WaitSec = 25)
$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb -s emulator-5554 shell 'am force-stop com.google.android.apps.nexuslauncher; am force-stop com.google.android.gms; echo 3 > /proc/sys/vm/drop_caches'
& $adb -s emulator-5554 shell am start -n com.lbpmobile.lbp3/org.libsdl.app.SDLActivity
Start-Sleep -Seconds 10
& $adb -s emulator-5554 shell 'settings put system accelerometer_rotation 0; settings put system user_rotation 1'
Start-Sleep -Seconds $WaitSec
Write-Output '--- pid ---'
& $adb -s emulator-5554 shell pidof com.lbpmobile.lbp3
Write-Output '--- logcat LBPMobile:I ---'
& $adb -s emulator-5554 shell logcat -d -s LBPMobile:I
Write-Output '--- screenshot ---'
& $adb -s emulator-5554 shell screencap -p /data/local/tmp/s1.png
& $adb -s emulator-5554 pull /data/local/tmp/s1.png 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\screenshot1.png'
