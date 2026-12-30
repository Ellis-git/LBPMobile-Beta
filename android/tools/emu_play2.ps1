$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb -s emulator-5554 shell logcat -c > $null
& $adb -s emulator-5554 shell input swipe 1000 850 1000 250 500
Start-Sleep -Seconds 1
& $adb -s emulator-5554 shell input swipe 1000 850 1000 250 500
Start-Sleep -Seconds 1
& $adb -s emulator-5554 shell input tap 596 1005
Start-Sleep -Seconds 4
Write-Output '--- logs ---'
& $adb -s emulator-5554 shell logcat -d -s LBPMobile:I | Select-String -Pattern 'tap down|tap up|Play|Starting|game_main|layout tab' | Select-Object -First 40
Write-Output '--- pid ---'
& $adb -s emulator-5554 shell pidof com.lbpmobile.lbp3
Write-Output '--- qemu ---'
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Select-Object Id,StartTime
