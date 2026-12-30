$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
$stage = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\move-staging'
$serial = 'emulator-5554'
$log = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\push_staged.log'
function Say($m) { $m | Out-File -Append $log; Write-Output $m }
Say ("=== PUSH START " + (Get-Date) + " ===")
Say ('--- df /data ---')
Say ((& $adb -s $serial shell df -h /data) -join "`n")
Say '--- game dump (13.6 GB) ---'
& $adb -s $serial push --sync "$stage\lbppc_tmp\." /data/local/tmp/lbppc 2>&1 | ForEach-Object { Say $_ }
Say '--- LBP3 (7.76 GB) ---'
& $adb -s $serial push --sync "$stage\LBP3\." /storage/emulated/0/LBP3 2>&1 | ForEach-Object { Say $_ }
Say ('--- verify ---')
Say ((& $adb -s $serial shell 'du -sh /data/local/tmp/lbppc /storage/emulated/0/LBP3; find /data/local/tmp/lbppc -type f | wc -l; find /storage/emulated/0/LBP3 -type f | wc -l') -join "`n")
Say ("=== PUSH DONE " + (Get-Date) + " ===")
