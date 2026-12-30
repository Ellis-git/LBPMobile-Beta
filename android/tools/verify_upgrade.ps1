$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
$stage = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\move-staging'
# wait for boot completion (up to 10 min)
$deadline = (Get-Date).AddSeconds(600)
$boot = $false
while ((Get-Date) -lt $deadline) {
    $b = (& $adb -s emulator-5554 shell getprop sys.boot_completed 2>$null) -join ''
    if ($b -match '1') { $boot = $true; break }
    if (-not (Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue)) { Write-Output 'QEMU_DIED'; break }
    Start-Sleep -Seconds 5
}
Write-Output ("BOOT_COMPLETED=" + $boot)
if (-not $boot) { exit 1 }

Write-Output '--- Android version proof ---'
& $adb -s emulator-5554 shell 'getprop ro.build.version.release; getprop ro.build.version.sdk; getprop ro.product.model'

Write-Output '--- LBP3 data intact? (expect 13G LBP3 + 14G lbppc) ---'
& $adb -s emulator-5554 shell 'du -sh /data/media/0/LBP3 /data/local/tmp/lbppc 2>/dev/null; ls /data/media/0/LBP3 | head -5'

Write-Output '--- Vulkan 1.3 probe on the upgraded AVD ---'
& $adb -s emulator-5554 root | Out-Null
Start-Sleep -Seconds 3
& $adb -s emulator-5554 wait-for-device
& $adb -s emulator-5554 shell mkdir -p /data/local/tmp/lbppc
& $adb -s emulator-5554 push 'C:\Users\pc\Desktop\LBPMobile-androidfiles\out\android\loader-test\probe_vulkan' /data/local/tmp/lbppc/probe_vulkan | Out-Null
& $adb -s emulator-5554 shell chmod 755 /data/local/tmp/lbppc/probe_vulkan
& $adb -s emulator-5554 shell /data/local/tmp/lbppc/probe_vulkan

Write-Output '--- install APK ---'
$ok = $false
for ($i = 1; $i -le 4 -and -not $ok; $i++) {
    $out = & $adb -s emulator-5554 install -r --no-incremental -g 'C:\Users\pc\Desktop\LBPMobile-androidfiles\out\android\LBPPC.apk' 2>&1 | Select-Object -Last 1
    Write-Output ("try " + $i + ": " + $out)
    if ("$out" -match 'Success') { $ok = $true } else { Start-Sleep -Seconds 5 }
}
Write-Output ("install_ok=" + $ok)

if ($ok -and (Test-Path "$stage\app_files")) {
    Write-Output '--- restore launcher settings ---'
    & $adb -s emulator-5554 push "$stage\app_files" /data/local/tmp/app_files | Out-Null
    & $adb -s emulator-5554 shell 'uid=$(stat -c %u /data/data/com.lbpmobile.lbp3); gid=$(stat -c %g /data/data/com.lbpmobile.lbp3); cp -r /data/local/tmp/app_files/. /data/data/com.lbpmobile.lbp3/files/ 2>/dev/null; chown -R $uid:$gid /data/data/com.lbpmobile.lbp3/files; rm -rf /data/local/tmp/app_files; ls -la /data/data/com.lbpmobile.lbp3/files'
}
Write-Output 'UPGRADE_VERIFY_DONE'
