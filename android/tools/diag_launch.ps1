Get-Process -Name qemu-system-x86_64, emulator -ErrorAction SilentlyContinue | Select-Object Id, ProcessName, StartTime | Format-Table -AutoSize
Write-Output '--- devices ---'
& 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb' devices
Write-Output '--- newest 5556 err ---'
$e = Get-ChildItem 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android' -Filter 'emulator-err*5556.log' | Sort-Object LastWriteTime -Descending | Select-Object -First 1
if ($e) { Get-Content $e.FullName | Select-Object -Last 25 }
Write-Output '--- newest 5556 out ---'
$o = Get-ChildItem 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android' -Filter 'emulator-out*5556.log' | Sort-Object LastWriteTime -Descending | Select-Object -First 1
if ($o) { Get-Content $o.FullName | Select-Object -Last 25 }
Write-Output '--- locks now ---'
Get-ChildItem "$env:USERPROFILE\.android\avd" -Recurse -Filter '*.lock' -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName }
