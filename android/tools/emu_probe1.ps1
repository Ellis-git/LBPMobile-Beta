$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb -s emulator-5554 shell logcat -c > 'C:\tmp\logclear.txt'
& $adb -s emulator-5554 shell input tap 596 600
Start-Sleep -Seconds 1
Write-Output '--- tap probe ---'
& $adb -s emulator-5554 shell logcat -d -s LBPMobile:I | Select-String -Pattern 'tap down' | Select-Object -First 2
