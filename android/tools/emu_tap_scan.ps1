$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
foreach ($y in @(258, 500, 700, 900, 1000, 1050)) {
  & $adb -s emulator-5554 shell logcat -c > $null
  & $adb -s emulator-5554 shell input tap 596 $y
  Start-Sleep -Seconds 1
  Write-Output ("=== y=" + $y + " ===")
  & $adb -s emulator-5554 shell logcat -d -s LBPMobile:I | Select-String -Pattern 'tap down' | Select-Object -First 2
}
