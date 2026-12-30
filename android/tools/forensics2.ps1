$avd = "$env:USERPROFILE\.android\avd\LBPPC_x86_64.avd"
Write-Output '--- ALL files in AVD dir (with sizes) ---'
Get-ChildItem $avd -File -Force | Sort-Object Length -Descending | Select-Object Name, @{n='MB';e={[math]::Round($_.Length/1MB,1)}}, LastWriteTime | Format-Table -AutoSize
Write-Output '--- qcow2 files anywhere under .android ---'
Get-ChildItem "$env:USERPROFILE\.android" -Recurse -Force -Filter '*.qcow2' -ErrorAction SilentlyContinue | Select-Object FullName, @{n='MB';e={[math]::Round($_.Length/1MB,1)}}, LastWriteTime | Format-Table -AutoSize
Write-Output '--- big image files in TEMP modified today ---'
Get-ChildItem $env:TEMP -Recurse -Force -Include '*.img','*.qcow2','*.raw' -ErrorAction SilentlyContinue | Where-Object { $_.Length -gt 100MB } | Select-Object FullName, @{n='GB';e={[math]::Round($_.Length/1GB,2)}}, LastWriteTime | Format-Table -AutoSize
Write-Output '--- emulator log lines about qcow/creating/deleting around boot ---'
$o = Get-ChildItem 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android' -Filter 'emulator-out*5554.log' | Sort-Object LastWriteTime -Descending | Select-Object -First 1
if ($o) { Select-String -Path $o.FullName -Pattern 'qcow|Crea|Delet|clean|snapshot|data partition' | Select-Object -First 20 | ForEach-Object Line }
