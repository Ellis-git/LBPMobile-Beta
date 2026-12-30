$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
$stage = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\move-staging'
& $adb -s emulator-5554 root | Out-Null
Start-Sleep -Seconds 3
& $adb -s emulator-5554 wait-for-device
& $adb -s emulator-5554 pull /data/data/com.lbpmobile.lbp3/files "$stage\app_files"
Get-ChildItem "$stage\app_files" -ErrorAction SilentlyContinue | ForEach-Object { Write-Output $_.Name }
Write-Output 'APPFILES_PULL_DONE'
