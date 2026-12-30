param()
$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb.exe'
$serial = 'emulator-5554'
$source = 'D:\LittleBigPlanet 3 - [US] [EN] [1.28]\.'
$remote = '/data/media/0/Download'
$log = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\push_sync_download.log'
function Say($m) { $m | Out-File -Append $log; Write-Output $m }
Say ("=== SYNC PUSH to /data/media/0/Download " + (Get-Date) + " ===")
& $adb -s $serial push --sync $source $remote 2>&1 | ForEach-Object { Say $_ }
Say '--- verify ---'
Say ((& $adb -s $serial shell "du -sh $remote 2>&1; find $remote -type f 2>/dev/null | wc -l") -join "`n")
Say ("=== DONE " + (Get-Date) + " ===")
