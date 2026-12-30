$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb kill-server 2>$null | Out-Null
Start-Sleep -Seconds 2
& $adb start-server 2>$null | Out-Null
Start-Sleep -Seconds 10
& $adb devices
$b = (& $adb -s emulator-5554 shell getprop sys.boot_completed 2>$null) -join ''
$sdk = (& $adb -s emulator-5554 shell getprop ro.build.version.sdk 2>$null) -join ''
Write-Output ("boot_completed=" + $b + " sdk=" + $sdk)
