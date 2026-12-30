param([string]$Serial = 'emulator-5554')
$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb.exe'
$stage = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\move-staging'
$tar = Join-Path $stage 'restore.tar'
$log = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\push_restore_tar.log'

function Say($m) { $m | Out-File -Append $log; Write-Output $m }

Say ("=== PUSH RESTORE TAR " + (Get-Date) + " ===")
Say ("tar: " + (Get-Item $tar).Length)
& $adb -s $Serial push $tar /data/local/tmp/restore.tar 2>&1 | ForEach-Object { Say $_ }
Say '--- extract on device ---'
& $adb -s $Serial shell 'tar -xf /data/local/tmp/restore.tar -C /data/local/tmp' 2>&1 | ForEach-Object { Say $_ }
Say '--- move extracted roots ---'
& $adb -s $Serial shell 'mv /data/local/tmp/lbppc_tmp /data/local/tmp/lbppc; mkdir -p /storage/emulated/0; mv /data/local/tmp/LBP3 /storage/emulated/0/LBP3; rm -f /data/local/tmp/restore.tar' 2>&1 | ForEach-Object { Say $_ }
Say '--- verify ---'
& $adb -s $Serial shell 'du -sh /data/local/tmp/lbppc /storage/emulated/0/LBP3; echo files:; find /data/local/tmp/lbppc -type f | wc -l; find /storage/emulated/0/LBP3 -type f | wc -l' 2>&1 | ForEach-Object { Say $_ }
Say ("=== RESTORE DONE " + (Get-Date) + " ===")
