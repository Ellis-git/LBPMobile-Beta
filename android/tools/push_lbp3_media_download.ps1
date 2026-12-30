param()
# The /storage/emulated/0 FUSE daemon is dead on this AVD ("Transport endpoint is not
# connected"), so write LBP3 into the Download folder's backing store inside the AVD:
# /data/media/0/Download. Nothing is copied outside the AVD.
$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb.exe'
$serial = 'emulator-5554'
$source = 'D:\LittleBigPlanet 3 - [US] [EN] [1.28]'
$remote = '/data/media/0/Download'
$log = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\push_download.log'
function Say($m) { $m | Out-File -Append $log; Write-Output $m }
Say ("=== PUSH TO AVD /data/media/0/Download " + (Get-Date) + " ===")
& $adb -s $serial root 2>&1 | ForEach-Object { Say $_ }
& $adb -s $serial wait-for-device
& $adb -s $serial shell "mkdir -p $remote"
& $adb -s $serial push "$source\." $remote 2>&1 | ForEach-Object { Say $_ }
Say '--- ownership ---'
& $adb -s $serial shell "chown -R media_rw:media_rw $remote" 2>&1 | ForEach-Object { Say $_ }
Say '--- verify ---'
Say ((& $adb -s $serial shell "du -sh $remote 2>&1; find $remote -type f 2>/dev/null | wc -l") -join "`n")
Say ("=== END " + (Get-Date) + " ===")
