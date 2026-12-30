$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
$log = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\push_staged.log'
$deadline = (Get-Date).AddSeconds(1800)
$boot = $false
while ((Get-Date) -lt $deadline) {
    $b = (& $adb -s emulator-5554 shell getprop sys.boot_completed 2>$null) -join ''
    if ($b -match '1') { $boot = $true; break }
    if (-not (Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue)) { "QEMU_DIED $(Get-Date)" | Out-File -Append $log; exit 1 }
    Start-Sleep -Seconds 10
}
if (-not $boot) { "BOOT_TIMEOUT $(Get-Date)" | Out-File -Append $log; exit 1 }
"BOOT_OK $(Get-Date) - starting push" | Out-File -Append $log
& 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\tools\push_staged_to_avd.ps1'
