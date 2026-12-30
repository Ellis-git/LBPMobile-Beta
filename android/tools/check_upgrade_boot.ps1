$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb devices
$b = (& $adb -s emulator-5554 shell getprop sys.boot_completed 2>$null) -join ''
$sdk = (& $adb -s emulator-5554 shell getprop ro.build.version.sdk 2>$null) -join ''
$rel = (& $adb -s emulator-5554 shell getprop ro.build.version.release 2>$null) -join ''
$z = (& $adb -s emulator-5554 shell getprop init.svc.zygote 2>$null) -join ''
Write-Output ("boot_completed=" + $b + " sdk=" + $sdk + " release=" + $rel + " zygote=" + $z)
$q = Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue
Write-Output ("qemu running=" + [bool]$q)
