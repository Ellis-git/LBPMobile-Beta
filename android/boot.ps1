$ErrorActionPreference = 'Stop'
$sdk = Join-Path $env:LOCALAPPDATA 'Android\Sdk'
$adb = Join-Path $sdk 'platform-tools\adb.exe'
$emu = Join-Path $sdk 'emulator\emulator.exe'
# RAM is overridden at launch only (the AVD's 1536M default is too small for LBP3);
# the AVD config on disk is not changed.
Write-Host 'Booting LBPPC_x86_64 (x86_64, Android 12, host GPU, 3 GiB RAM)...'
Start-Process -FilePath $emu -ArgumentList @('-avd', 'LBPPC_x86_64', '-gpu', 'host', '-memory', '3072')
& $adb wait-for-device
while ((& $adb shell getprop sys.boot_completed).Trim() -ne '1') { Start-Sleep -Seconds 2 }
Write-Host 'Emulator booted.'
& $adb shell getprop ro.build.version.release
& $adb shell getprop ro.product.cpu.abi
