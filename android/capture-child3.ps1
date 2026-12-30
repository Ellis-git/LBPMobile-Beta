$ErrorActionPreference = "Continue"
$emu = "C:\Users\pc\AppData\Local\Android\Sdk\emulator"
$qdir = "$emu\qemu\windows-x86_64"
$d = "C:\Users\pc\Desktop\LBPMobile-androidfiles\android"

$env:PATH = "$qdir;$emu;$emu\lib64;$emu\lib64\qt\lib;$emu\bin64;$emu\lib;$env:PATH"
$env:ANDROID_EMULATOR_WAIT_TIME_BEFORE_KILL = "86400"

Remove-Item "$d\capture-out.log","$d\capture-err.log" -Force -ErrorAction SilentlyContinue

$before = @()
try { $before = @(Get-Process -Name qemu-system-aarch64 -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Id) } catch {}

$p = Start-Process -FilePath "$qdir\qemu-system-aarch64.exe" `
     -ArgumentList @("-avd","LBPPC_arm64","-avd-arch","arm64","-gpu","host","-memory","2048","-verbose","-log-detailed","-no-snapshot") `
     -WorkingDirectory $emu -PassThru -WindowStyle Minimized `
     -RedirectStandardOutput "$d\capture-out.log" -RedirectStandardError "$d\capture-err.log"
Write-Output ("front-end pid={0}" -f $p.Id)

$childCmd = $null
$childPid = $null
$deadline = (Get-Date).AddSeconds(40)
while ((Get-Date) -lt $deadline -and -not $childCmd) {
  Start-Sleep -Milliseconds 100
  $now = @()
  try { $now = @(Get-Process -Name qemu-system-aarch64 -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Id) } catch {}
  $new = $now | Where-Object { $_ -ne $p.Id -and ($before -notcontains $_) }
  if ($new) {
    $childPid = $new | Select-Object -First 1
    $ci = Get-CimInstance Win32_Process -Filter "ProcessId=$childPid" -ErrorAction SilentlyContinue
    if ($ci) {
      $childCmd = $ci.CommandLine
      Write-Output ("CHILD pid={0} parent={1}" -f $ci.ProcessId, $ci.ParentProcessId)
    }
    break
  }
}

Write-Output "=== CHILD COMMAND LINE ==="
if ($childCmd) {
  $childCmd | Set-Content "$d\phase2-real-cmdline.txt" -Encoding UTF8
  Write-Output $childCmd
} else { Write-Output "  NOT FOUND" }

Write-Output "=== cleanup ==="
Get-Process -Name qemu-system-aarch64,netsimd -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
Start-Sleep -Milliseconds 500
$left = @(Get-Process -Name qemu-system-aarch64 -ErrorAction SilentlyContinue)
Write-Output ("  remaining={0}" -f $left.Count)
