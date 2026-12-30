$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
$stage = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\move-staging'
Write-Output '--- devices ---'
& $adb devices
Write-Output '--- staged folders ---'
Get-ChildItem $stage -ErrorAction SilentlyContinue | ForEach-Object {
    $size = (Get-ChildItem $_.FullName -Recurse -File -ErrorAction SilentlyContinue | Measure-Object Length -Sum).Sum
    Write-Output ($_.Name + '  ' + [math]::Round($size / 1GB, 2) + ' GB')
}
Write-Output '--- old AVD LBP3 size ---'
& $adb -s emulator-5554 shell 'du -sh /data/media/0/LBP3 2>/dev/null' 2>$null
