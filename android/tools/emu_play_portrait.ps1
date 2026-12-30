$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb -s emulator-5554 shell logcat -c > 'C:\tmp\logclear.txt'
& $adb -s emulator-5554 shell input tap 87 900
Start-Sleep -Seconds 3
Write-Output '--- launcher log ---'
& $adb -s emulator-5554 shell logcat -d -s LBPMobile:I | Select-String -Pattern 'tap down|tap up|Play|Starting|game_main' | Select-Object -First 20
Write-Output '--- pid ---'
& $adb -s emulator-5554 shell pidof com.lbpmobile.lbp3
Write-Output '--- qemu ---'
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Select-Object Id,StartTime
