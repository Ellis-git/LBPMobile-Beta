$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
Write-Output '--- push log tail ---'
Get-Content 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\push_staged.log' -ErrorAction SilentlyContinue | Select-Object -Last 10
Write-Output '--- LBP3 on device right now ---'
& $adb -s emulator-5554 shell 'ls /storage/emulated/0/LBP3 2>&1 | head -8; du -sh /storage/emulated/0/LBP3 /data/local/tmp/lbppc 2>/dev/null'
Write-Output '--- push processes ---'
Get-CimInstance Win32_Process -Filter "Name='adb.exe'" | Where-Object { $_.CommandLine -match 'push' } | Select-Object ProcessId, CommandLine | Format-List
