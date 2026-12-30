$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb -s emulator-5554 shell screencap -p /data/local/tmp/s3.png
& $adb -s emulator-5554 pull /data/local/tmp/s3.png 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\shot_playtest2.png'
Write-Output 'pulled s3'
