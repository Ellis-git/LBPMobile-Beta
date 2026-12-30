$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb -s emulator-5554 shell am force-stop com.lbpmobile.lbp3
& $adb -s emulator-5554 shell 'am force-stop com.google.android.apps.nexuslauncher; am force-stop com.google.android.gms'
& $adb -s emulator-5554 shell am start -n com.lbpmobile.lbp3/org.libsdl.app.SDLActivity
Start-Sleep -Seconds 12
& $adb -s emulator-5554 shell logcat -c > 'C:\tmp\logclear.txt'
& $adb -s emulator-5554 shell input tap 500 500
Start-Sleep -Seconds 1
Write-Output '--- probe tap ---'
& $adb -s emulator-5554 shell logcat -d -s LBPMobile:I | Select-String -Pattern 'tap down' | Select-Object -First 2
Write-Output '--- pid ---'
& $adb -s emulator-5554 shell pidof com.lbpmobile.lbp3
