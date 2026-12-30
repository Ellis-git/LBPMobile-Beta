$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
$stage = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\move-staging'
$serial = 'emulator-5556'

Write-Output '--- check data partition on the Android 16 AVD ---'
& $adb -s $serial shell df -h /data

Write-Output '--- push /data/local/tmp/lbppc (13.6 GB) ---'
& $adb -s $serial shell mkdir -p /data/local/tmp/lbppc
& $adb -s $serial push "$stage\lbppc_tmp\." /data/local/tmp/lbppc
Write-Output '--- push /storage/emulated/0/LBP3 ---'
& $adb -s $serial shell mkdir -p /storage/emulated/0/LBP3
& $adb -s $serial push "$stage\LBP3\." /storage/emulated/0/LBP3

Write-Output '--- install APK ---'
$ok = $false
for ($i = 1; $i -le 4 -and -not $ok; $i++) {
    $out = & $adb -s $serial install -r --no-incremental -g 'C:\Users\pc\Desktop\LBPMobile-androidfiles\out\android\LBPPC.apk' 2>&1 | Select-Object -Last 1
    Write-Output ("try " + $i + ": " + $out)
    if ("$out" -match 'Success') { $ok = $true } else { Start-Sleep -Seconds 5 }
}
Write-Output ("install_ok=" + $ok)

if ($ok -and (Test-Path "$stage\app_files")) {
    Write-Output '--- migrate launcher settings ---'
    & $adb -s $serial push "$stage\app_files" /data/local/tmp/app_files | Out-Null
    & $adb -s $serial shell 'uid=$(stat -c %u /data/data/com.lbpmobile.lbp3); gid=$(stat -c %g /data/data/com.lbpmobile.lbp3); cp -r /data/local/tmp/app_files/. /data/data/com.lbpmobile.lbp3/files/ 2>/dev/null; chown -R $uid:$gid /data/data/com.lbpmobile.lbp3/files; rm -rf /data/local/tmp/app_files; ls -la /data/data/com.lbpmobile.lbp3/files'
}
Write-Output 'PUSH_ALL_DONE'
