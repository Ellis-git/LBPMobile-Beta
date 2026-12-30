$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb devices
Get-Process qemu-system-x86_64, emulator -ErrorAction SilentlyContinue | Select-Object Id, ProcessName, StartTime, MainWindowTitle | Format-Table -AutoSize
$o = Get-ChildItem 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android' -Filter 'emulator-out*5554.log' | Sort-Object LastWriteTime -Descending | Select-Object -First 1
if ($o) { Write-Output ("log: " + $o.Name); Get-Content $o.FullName -Tail 12 }
$e = Get-ChildItem 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android' -Filter 'emulator-err*5554.log' | Sort-Object LastWriteTime -Descending | Select-Object -First 1
if ($e) { Write-Output ("err: " + $e.Name); Get-Content $e.FullName -Tail 8 }
