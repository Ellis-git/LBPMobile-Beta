# 1) stop only the PUSH adb process (never touches the pull on 5554)
Get-CimInstance Win32_Process -Filter "Name='adb.exe'" | Where-Object { $_.CommandLine -match 'push' } | ForEach-Object {
    Write-Output ("stopping push adb pid=" + $_.ProcessId)
    Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue
}
# 2) inspect AVD 16 data images + config
$dir = "$env:USERPROFILE\.android\avd\LBPPC_x86_64_16.avd"
Get-ChildItem $dir -Filter 'userdata*' | Select-Object Name, @{n='GB';e={[math]::Round($_.Length/1GB,2)}} | Format-Table -AutoSize
Get-ChildItem $dir -Filter '*.img' | Select-Object Name, @{n='GB';e={[math]::Round($_.Length/1GB,2)}} | Format-Table -AutoSize
Select-String -Path "$dir\config.ini" -Pattern 'disk.dataPartition' | ForEach-Object Line
# 3) does the running emulator have any resize log lines?
$o = Get-ChildItem 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android' -Filter 'emulator-out*5556.log' | Sort-Object LastWriteTime -Descending | Select-Object -First 1
if ($o) { Select-String -Path $o.FullName -Pattern 'data partition|resize|userdata' | Select-Object -First 8 | ForEach-Object Line }
