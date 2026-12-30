$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb -s emulator-5554 root | Out-Null
Start-Sleep -Seconds 3
& $adb -s emulator-5554 wait-for-device
Write-Output '--- data intact (as root) ---'
& $adb -s emulator-5554 shell 'du -sh /data/media/0/LBP3; du -sh /data/local/tmp/lbppc; find /data/media/0/LBP3 -type f | wc -l; find /data/local/tmp/lbppc -type f | wc -l'
Write-Output '--- LBP3 top level ---'
& $adb -s emulator-5554 shell 'ls -la /data/media/0/LBP3 | head -8'
Write-Output 'DATA_CHECK_DONE'
