$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
$appPid = (& $adb -s emulator-5554 shell pidof com.lbpmobile.lbp3) -join ''
Write-Output "pid=$appPid"
if (-not $appPid) { Write-Output 'app not running'; exit }
& $adb -s emulator-5554 shell debuggerd -b $appPid > 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\threaddump.txt' 2>&1
$lines = Get-Content 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\threaddump.txt'
$out = @()
foreach ($l in $lines) {
    if ($out.Count -gt 0 -and $l -match '^-----') { break }
    $out += $l
}
$out | Select-Object -First 60
