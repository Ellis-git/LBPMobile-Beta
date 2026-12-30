$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
Write-Output ('boot_completed=' + ((& $adb -s emulator-5554 shell getprop sys.boot_completed) -join ''))
Write-Output ('zygote=' + ((& $adb -s emulator-5554 shell getprop init.svc.zygote) -join ''))
Write-Output ('bootanim=' + ((& $adb -s emulator-5554 shell getprop init.svc.bootanim) -join ''))
Write-Output '--- recent fatal logcat ---'
& $adb -s emulator-5554 shell logcat -d -v brief 2>&1 | Select-String -Pattern 'FATAL|CANNOT LINK|crash|died|vulkan' | Select-Object -Last 20
