$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
Write-Output '--- crash lines ---'
& $adb -s emulator-5554 shell logcat -d -v brief | Select-String -Pattern 'FATAL|Fault|signal|SIGSEGV|abort|Assertion|STOP|lbppc|LBPMobile|GPU' | Select-Object -First 60
Write-Output '--- game.log ---'
& $adb -s emulator-5554 shell 'run-as com.lbpmobile.lbp3 cat files/user/game.log' 2>&1 | Select-Object -First 80
