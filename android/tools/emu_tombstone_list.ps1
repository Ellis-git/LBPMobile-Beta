$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb -s emulator-5554 root
Start-Sleep -Seconds 3
& $adb -s emulator-5554 wait-for-device
Write-Output '--- tombstones ---'
& $adb -s emulator-5554 shell 'ls -la /data/tombstones 2>&1'
