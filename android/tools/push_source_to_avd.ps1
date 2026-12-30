param()
$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb.exe'
$serial = 'emulator-5554'
$source = 'D:\LittleBigPlanet 3 - [US] [EN] [1.28]\.'
$remote = '/data/local/tmp/lbppc'
& $adb -s $serial push $source $remote
Write-Output ('PUSH_DONE remote=' + $remote)
