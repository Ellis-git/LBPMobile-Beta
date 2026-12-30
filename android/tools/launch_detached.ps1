# Launch the AVD detached from this shell so server restarts can't kill it.
$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb.exe'
& $adb emu kill 2>$null | Out-Null
Get-Process qemu-system-x86_64, emulator -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
$avdDir = "$env:USERPROFILE\.android\avd\LBPPC_x86_64.avd"
foreach ($f in (Get-ChildItem $avdDir -Filter '*.lock' -ErrorAction SilentlyContinue)) { Remove-Item $f.FullName -Force -ErrorAction SilentlyContinue }

$emu = 'C:\Users\pc\AppData\Local\Android\Sdk\emulator\emulator.exe'
$cmd = '"' + $emu + '" -avd LBPPC_x86_64 -gpu host -no-metrics -no-boot-anim -no-snapshot-load -port 5554'
$r = Invoke-CimMethod -ClassName Win32_Process -MethodName Create -Arguments @{ CommandLine = $cmd; CurrentDirectory = 'C:\Users\pc\AppData\Local\Android\Sdk\emulator' }
Write-Output ("launch result=" + $r.ReturnValue + " pid=" + $r.ProcessId)
Start-Sleep -Seconds 25
Get-Process qemu-system-x86_64, emulator -ErrorAction SilentlyContinue | Select-Object Id, ProcessName, StartTime, MainWindowTitle | Format-Table -AutoSize
