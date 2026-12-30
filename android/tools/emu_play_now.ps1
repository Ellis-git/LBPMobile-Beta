$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb -s emulator-5554 shell logcat -c > 'C:\tmp\logclear.txt'
& $adb -s emulator-5554 shell input tap 87 900
Start-Sleep -Seconds 5
Write-Output '--- launcher log ---'
& $adb -s emulator-5554 shell logcat -d -s LBPMobile:I | Select-String -Pattern 'tap down|tap up|Play|Starting|game_main|Vulkan' | Select-Object -First 12
Write-Output '--- pid / qemu ---'
& $adb -s emulator-5554 shell pidof com.lbpmobile.lbp3
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Select-Object Id
& $adb -s emulator-5554 shell screencap -p /data/local/tmp/s7.png
& $adb -s emulator-5554 pull /data/local/tmp/s7.png 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\shot_s7.png'
