$dir = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android'
Write-Output '--- newest err log ---'
$e = Get-ChildItem $dir -Filter 'emulator-err*5556.log' -ErrorAction SilentlyContinue | Sort-Object LastWriteTime -Descending | Select-Object -First 1
if ($e) { Get-Content $e.FullName | Select-Object -Last 15 }
Write-Output '--- newest out log ---'
$o = Get-ChildItem $dir -Filter 'emulator-out*5556.log' -ErrorAction SilentlyContinue | Sort-Object LastWriteTime -Descending | Select-Object -First 1
if ($o) { Get-Content $o.FullName | Select-Object -Last 10 }
