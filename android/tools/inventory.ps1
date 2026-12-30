$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
Write-Host '--- old AVD data ---'
& $adb -s emulator-5554 shell 'du -sh /storage/emulated/0/LBP3 /data/local/tmp/lbppc 2>/dev/null; df -h /data | tail -1'
Write-Host '--- host disk ---'
Get-PSDrive C | Select-Object Used, Free | Format-List
Write-Host '--- existing AVDs ---'
& 'C:\Users\pc\AppData\Local\Android\Sdk\emulator\emulator.exe' -list-avds
