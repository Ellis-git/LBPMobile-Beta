param()
# Push LBP3 into the AVD's Download folder through its backing store (/data/media/0/Download),
# because the /storage/emulated/0 FUSE daemon is currently dead ("Transport endpoint is not connected").
$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb.exe'
$serial = 'emulator-5554'
$source = 'D:\LittleBigPlanet 3 - [US] [EN] [1.28]'
$remote = '/data/media/0/Download/LittleBigPlanet 3 - [US] [EN] [1.28]'
$log = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\push_download.log'
function Say($m) { $m | Out-File -Append $log; Write-Output $m }
Say ("=== PUSH TO /data/media/0/Download " + (Get-Date) + " ===")
Say ("source: " + $source)
& $adb -s $serial shell "mkdir -p `"$remote`""
& $adb -s $serial push "$source\." "$remote" 2>&1 | ForEach-Object { Say $_ }
Say '--- fix ownership ---'
& $adb -s $serial shell "chown -R media_rw:media_rw `"/data/media/0/Download/LittleBigPlanet 3 - [US] [EN] [1.28]`"" 2>&1 | ForEach-Object { Say $_ }
Say '--- verify ---'
Say ((& $adb -s $serial shell 'du -sh "/data/media/0/Download/LittleBigPlanet 3 - [US] [EN] [1.28]" 2>&1; find "/data/media/0/Download/LittleBigPlanet 3 - [US] [EN] [1.28]" -type f 2>/dev/null | wc -l') -join "`n")
Say ("=== DONE " + (Get-Date) + " ===")
