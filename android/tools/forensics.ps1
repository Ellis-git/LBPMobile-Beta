$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
Write-Output '--- what exists now on the device ---'
& $adb -s emulator-5554 shell 'df -h /data; ls /data/media/ 2>&1; ls /data/media/0/ 2>&1 | head; ls /data/local/tmp/ 2>&1'
Write-Output '--- AVD disk files (image/qcow2/snapshots) ---'
$avd = "$env:USERPROFILE\.android\avd\LBPPC_x86_64.avd"
Get-ChildItem $avd -File | Sort-Object Length -Descending | Select-Object -First 12 Name, @{n='GB';e={[math]::Round($_.Length/1GB,2)}}, LastWriteTime | Format-Table -AutoSize
Write-Output '--- snapshots dir ---'
Get-ChildItem "$avd\snapshots" -Recurse -ErrorAction SilentlyContinue | Select-Object -First 15 FullName, Length, LastWriteTime | Format-Table -AutoSize
Write-Output '--- emulator log: userdata/wipe lines ---'
$o = Get-ChildItem 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android' -Filter 'emulator-out*5554.log' | Sort-Object LastWriteTime -Descending | Select-Object -First 1
if ($o) { Select-String -Path $o.FullName -Pattern 'userdata|wipe|format|resize|data partition' | Select-Object -First 15 | ForEach-Object Line }
