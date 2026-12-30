# Restore the known-good Android 16 overlays and relaunch detached.
$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
& $adb emu kill 2>$null | Out-Null
Get-Process qemu-system-x86_64, emulator -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
Start-Sleep -Seconds 4
$avdDir = "$env:USERPROFILE\.android\avd\LBPPC_x86_64.avd"
$wipes = Get-ChildItem $avdDir -Filter '*.qcow2.wipe.*' -ErrorAction SilentlyContinue
foreach ($w in $wipes) {
    $new = $w.Name -replace '\.wipe\..+$', ''
    $dest = Join-Path $avdDir $new
    if (Test-Path $dest) { Remove-Item $dest -Force -ErrorAction SilentlyContinue }
    Rename-Item $w.FullName $new -ErrorAction SilentlyContinue
    Write-Output ("restored " + $new)
}
Get-ChildItem $avdDir -Filter '*.lock' -ErrorAction SilentlyContinue | ForEach-Object { Remove-Item $_.FullName -Force -ErrorAction SilentlyContinue }
$emu = 'C:\Users\pc\AppData\Local\Android\Sdk\emulator\emulator.exe'
$cmd = '"' + $emu + '" -avd LBPPC_x86_64 -gpu host -no-metrics -no-boot-anim -no-snapshot-load -port 5554'
$r = Invoke-CimMethod -ClassName Win32_Process -MethodName Create -Arguments @{ CommandLine = $cmd; CurrentDirectory = 'C:\Users\pc\AppData\Local\Android\Sdk\emulator' }
Write-Output ("relaunch result=" + $r.ReturnValue + " pid=" + $r.ProcessId)
Start-Sleep -Seconds 20
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Select-Object Id, StartTime, MainWindowTitle | Format-Table -AutoSize
