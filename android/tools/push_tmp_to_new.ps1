$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
$stage = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\move-staging'
$serial = 'emulator-5556'
Write-Output '--- data partition ---'
& $adb -s $serial shell df -h /data
Write-Output '--- push /data/local/tmp/lbppc (13.6 GB staged, complete) ---'
& $adb -s $serial shell mkdir -p /data/local/tmp/lbppc
& $adb -s $serial push "$stage\lbppc_tmp\." /data/local/tmp/lbppc
Write-Output '--- sizes after push ---'
& $adb -s $serial shell 'du -sh /data/local/tmp/lbppc; find /data/local/tmp/lbppc -type f | wc -l'
Write-Output 'TMP_PUSH_DONE'
