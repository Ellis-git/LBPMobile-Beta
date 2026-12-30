# In-place upgrade: point AVD LBPPC_x86_64 at the Android 16 (API 36) system image,
# keeping its data partition (LBP3 data) intact.
$avd = "$env:USERPROFILE\.android\avd\LBPPC_x86_64.avd"
$cfg = "$avd\config.ini"
$bak = "$avd\config.api31.ini.bak"
if (-not (Test-Path $bak)) {
    Copy-Item $cfg $bak
    Write-Output "backup created: $bak"
}
$lines = Get-Content $cfg
$lines = $lines | ForEach-Object {
    if ($_ -match '^image\.sysdir\.1\s*=') { 'image.sysdir.1 = system-images\android-36\google_apis\x86_64\' } else { $_ }
}
$lines | Set-Content $cfg
Write-Output '--- updated config ---'
Select-String -Path $cfg -Pattern 'image.sysdir|disk.dataPartition.size|abi.type' | ForEach-Object Line

# avd.ini target line (used by tooling)
$ini = "$avd\avd.ini"
if (Test-Path $ini) {
    $ilines = Get-Content $ini | ForEach-Object {
        if ($_ -match '^target=android-\d+$') { 'target=android-36' } else { $_ }
    }
    $ilines | Set-Content $ini
    Write-Output '--- avd.ini ---'
    Get-Content $ini
}

# stop any running emulators (config is read at boot)
Get-Process qemu-system-x86_64, emulator -ErrorAction SilentlyContinue | ForEach-Object {
    Write-Output ("stopping " + $_.ProcessName + " pid=" + $_.Id)
    Stop-Process -Id $_.Id -Force -ErrorAction SilentlyContinue
}
Start-Sleep -Seconds 3
Write-Output 'UPGRADE_CONFIG_DONE'
