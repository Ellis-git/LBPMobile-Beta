# Stop the emulator, then set aside the freshly created (tiny) overlay files.
# The 64 GB base image still has its 11/22 timestamp = old data should still be inside.
$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb -s emulator-5554 emu kill 2>$null | Out-Null
Start-Sleep -Seconds 5
Get-Process qemu-system-x86_64, emulator -ErrorAction SilentlyContinue | ForEach-Object {
    Stop-Process -Id $_.Id -Force -ErrorAction SilentlyContinue
}
Start-Sleep -Seconds 2
$avd = "$env:USERPROFILE\.android\avd\LBPPC_x86_64.avd"
$tag = Get-Date -Format 'MMdd_HHmm'
foreach ($n in @('userdata-qemu.img.qcow2', 'encryptionkey.img.qcow2', 'cache.img.qcow2')) {
    $f = Join-Path $avd $n
    if (Test-Path $f) {
        Rename-Item $f "$n.wipe.$tag" -ErrorAction SilentlyContinue
        Write-Output ("set aside " + $n)
    }
}
Write-Output '--- remaining qcow2 overlays ---'
Get-ChildItem $avd -Filter '*.qcow2' | ForEach-Object { $_.Name + '  ' + $_.LastWriteTime }
Write-Output 'OVERLAYS_ASIDE_DONE'
