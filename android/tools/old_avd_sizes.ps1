$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb -s emulator-5554 root
Start-Sleep -Seconds 3
& $adb -s emulator-5554 wait-for-device
Write-Output '--- LBP3 folder ---'
& $adb -s emulator-5554 shell 'ls -la /storage/emulated/0/LBP3 2>&1 | head -5; du -sh /storage/emulated/0/LBP3 2>&1'
Write-Output '--- lbppc tmp ---'
& $adb -s emulator-5554 shell 'du -sh /data/local/tmp/lbppc; ls /data/local/tmp/lbppc'
Write-Output '--- app data ---'
& $adb -s emulator-5554 shell 'du -sh /data/data/com.lbpmobile.lbp3/files; ls /data/data/com.lbpmobile.lbp3/files'
