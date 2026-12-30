$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
$stage = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\move-staging'
New-Item -ItemType Directory -Force -Path $stage | Out-Null
Write-Output '--- pull /data/local/tmp/lbppc ---'
& $adb -s emulator-5554 pull /data/local/tmp/lbppc "$stage\lbppc_tmp"
Write-Output '--- pull /storage/emulated/0/LBP3 ---'
& $adb -s emulator-5554 pull /storage/emulated/0/LBP3 "$stage\LBP3"
Write-Output '--- pull app files ---'
& $adb -s emulator-5554 pull /data/data/com.lbpmobile.lbp3/files "$stage\app_files"
Write-Output '--- staged sizes ---'
Get-ChildItem $stage | ForEach-Object { Write-Output ($_.Name) }
& $adb -s emulator-5554 shell 'du -sh /data/local/tmp/lbppc /storage/emulated/0/LBP3'
Write-Output '--- done ---'
