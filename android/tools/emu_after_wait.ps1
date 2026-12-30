param([int]$Wait = 40)
$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
Start-Sleep -Seconds $Wait
Write-Output '--- pid ---'
& $adb -s emulator-5554 shell pidof com.lbpmobile.lbp3
Write-Output '--- qemu alive ---'
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Select-Object Id
Write-Output '--- game.log (last 40) ---'
& $adb -s emulator-5554 shell 'run-as com.lbpmobile.lbp3 cat files/user/game.log' > 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\game-current.log' 2>&1
Get-Content 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\game-current.log' | Select-Object -Last 40
