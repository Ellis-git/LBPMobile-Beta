$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
$stage = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\move-staging'
& $adb -s emulator-5554 root
Start-Sleep -Seconds 3
& $adb -s emulator-5554 wait-for-device
Write-Output '--- pull /data/media/0/LBP3 (root path, no FUSE) ---'
& $adb -s emulator-5554 pull /data/media/0/LBP3 "$stage\LBP3"
Write-Output '--- pull app files ---'
& $adb -s emulator-5554 pull /data/data/com.lbpmobile.lbp3/files "$stage\app_files"
Write-Output '--- source sizes on old AVD ---'
& $adb -s emulator-5554 shell 'du -sh /data/media/0/LBP3 /data/local/tmp/lbppc'
Write-Output '--- done ---'
