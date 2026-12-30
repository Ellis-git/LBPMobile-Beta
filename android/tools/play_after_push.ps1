$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
$pushLog = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\push_staged.log'
$out = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\play_result.log'
function Say($m) { $m | Out-File -Append $out; Write-Output $m }
"=== WAITING FOR PUSH $(Get-Date) ===" | Out-File $out
$deadline = (Get-Date).AddHours(5)
$done = $false
while ((Get-Date) -lt $deadline) {
    $txt = Get-Content $pushLog -ErrorAction SilentlyContinue | Out-String
    if ($txt -match 'PUSH DONE') { $done = $true; break }
    if (-not (Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue)) { Say 'QEMU_DIED'; exit 1 }
    Start-Sleep -Seconds 30
}
if (-not $done) { Say 'PUSH_TIMEOUT'; exit 1 }
Say ("=== PUSH COMPLETE " + (Get-Date) + " ===")
Say ('--- final sizes ---')
Say ((& $adb -s emulator-5554 shell 'du -sh /data/local/tmp/lbppc /storage/emulated/0/LBP3; find /data/local/tmp/lbppc -type f | wc -l; find /storage/emulated/0/LBP3 -type f | wc -l') -join "`n")

Say '--- launch app ---'
& $adb -s emulator-5554 shell am force-stop com.lbpmobile.lbp3
& $adb -s emulator-5554 shell 'rm -f /data/data/com.lbpmobile.lbp3/files/user/game.log'
& $adb -s emulator-5554 shell 'settings put system accelerometer_rotation 0; settings put system user_rotation 0'
Start-Sleep -Seconds 4
& $adb -s emulator-5554 shell am start -n com.lbpmobile.lbp3/org.libsdl.app.SDLActivity
Start-Sleep -Seconds 14
& $adb -s emulator-5554 shell logcat -c 2>$null | Out-Null
Say '--- tapping Play ---'
& $adb -s emulator-5554 shell input tap 87 900
Start-Sleep -Seconds 10
Say '--- launcher log ---'
Say ((& $adb -s emulator-5554 shell logcat -d -s LBPMobile:I | Select-String -Pattern 'tap down|Play|Starting|game_main|Vulkan|driver' | Select-Object -First 20 | ForEach-Object Line) -join "`n")
Say '--- app pid / qemu ---'
Say (& $adb -s emulator-5554 shell pidof com.lbpmobile.lbp3)
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | ForEach-Object { Say ("qemu pid=" + $_.Id) }
Say '--- game.log tail ---'
Say ((& $adb -s emulator-5554 shell 'cat /data/data/com.lbpmobile.lbp3/files/user/game.log' 2>&1 | Select-Object -Last 30) -join "`n")
Say '=== PLAY_DONE ==='
