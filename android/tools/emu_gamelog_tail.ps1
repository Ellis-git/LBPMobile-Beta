$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb -s emulator-5554 shell 'run-as com.lbpmobile.lbp3 cat files/user/game.log' > 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\game-current.log' 2>&1
Write-Output '--- last 40 lines of game.log ---'
Get-Content 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\game-current.log' | Select-Object -Last 40
Write-Output '--- tombstone / crash reason ---'
& $adb -s emulator-5554 shell logcat -d -v brief | Select-String -Pattern 'Fatal signal|FATAL EXCEPTION|libmain|backtrace|Abort message|DEBUG   :' | Select-Object -First 30
