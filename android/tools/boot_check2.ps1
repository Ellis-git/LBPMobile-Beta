$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
foreach ($s in @('emulator-5554', 'emulator-5556')) {
    Write-Output "--- $s ---"
    $b = (& $adb -s $s shell getprop sys.boot_completed 2>$null) -join ''
    $z = (& $adb -s $s shell getprop init.svc.zygote 2>$null) -join ''
    Write-Output ("boot_completed=" + $b + "  zygote=" + $z)
}
