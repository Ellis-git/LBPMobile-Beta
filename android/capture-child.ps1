$ErrorActionPreference = "Continue"
$emu = "C:\Users\pc\AppData\Local\Android\Sdk\emulator"
$qdir = "$emu\qemu\windows-x86_64"
$d = "C:\Users\pc\Desktop\LBPMobile-androidfiles\android"

$env:PATH = "$qdir;$emu;$emu\lib64;$emu\lib64\qt\lib;$emu\bin64;$emu\lib;$env:PATH"
$env:ANDROID_EMULATOR_WAIT_TIME_BEFORE_KILL = "86400"

# start phase 1 (the front-end) exactly like launch-aarch64.bat does
$p = Start-Process -FilePath "$qdir\qemu-system-aarch64.exe" `
     -ArgumentList @("-avd","LBPPC_arm64","-avd-arch","arm64","-gpu","host","-memory","2048","-verbose","-log-detailed","-no-snapshot") `
     -WorkingDirectory $emu -PassThru -WindowStyle Minimized
Write-Output ("started front-end pid={0}" -f $p.Id)

# give it time to spawn the real qemu child
$childCmd = $null
foreach ($i in 1..12) {
  Start-Sleep -Milliseconds 1500
  $procs = Get-CimInstance Win32_Process -Filter "Name='qemu-system-aarch64.exe'" -ErrorAction SilentlyContinue
  $child = $procs | Where-Object { $_.ProcessId -ne $p.Id }
  if ($child) {
    Write-Output ("--- CHILD found after {0:N1}s: pid={1} parent={2}" -f ($i*1.5), $child.ProcessId, $child.ParentProcessId)
    $childCmd = $child.CommandLine
    break
  }
}

Write-Output "=== ALL qemu-system-aarch64 processes ==="
Get-CimInstance Win32_Process -Filter "Name='qemu-system-aarch64.exe'" -ErrorAction SilentlyContinue |
  ForEach-Object { Write-Output ("  pid={0} parent={1}" -f $_.ProcessId, $_.ParentProcessId) }

Write-Output "=== CHILD COMMAND LINE (full) ==="
if ($childCmd) {
  $childCmd | Set-Content "$d\phase2-real-cmdline.txt" -Encoding UTF8
  Write-Output $childCmd
} else {
  Write-Output "  NO CHILD SPAWNED (front-end may have exited or is still working)"
}

# cleanup: kill everything we started
Write-Output "=== cleanup ==="
Get-CimInstance Win32_Process -Filter "Name='qemu-system-aarch64.exe'" -ErrorAction SilentlyContinue |
  ForEach-Object { Write-Output ("  killing pid={0}" -f $_.ProcessId); Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue }
Get-CimInstance Win32_Process -Filter "Name='netsimd.exe'" -ErrorAction SilentlyContinue |
  ForEach-Object { Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue }
Start-Sleep -Milliseconds 500
$left = @(Get-CimInstance Win32_Process -Filter "Name='qemu-system-aarch64.exe'" -ErrorAction SilentlyContinue)
Write-Output ("  remaining qemu processes: {0}" -f $left.Count)
