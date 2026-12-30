$ErrorActionPreference = "Continue"
$emu = "C:\Users\pc\AppData\Local\Android\Sdk\emulator"
$qdir = "$emu\qemu\windows-x86_64"
$d = "C:\Users\pc\Desktop\LBPMobile-androidfiles\android"

$env:PATH = "$qdir;$emu;$emu\lib64;$emu\lib64\qt\lib;$emu\bin64;$emu\lib;$env:PATH"
$env:ANDROID_EMULATOR_WAIT_TIME_BEFORE_KILL = "86400"

# clean stale locks from previous killed runs
Remove-Item "$d\capture-out.log" -Force -ErrorAction SilentlyContinue

$p = Start-Process -FilePath "$qdir\qemu-system-aarch64.exe" `
     -ArgumentList @("-avd","LBPPC_arm64","-avd-arch","arm64","-gpu","host","-memory","2048","-verbose","-log-detailed","-no-snapshot") `
     -WorkingDirectory $emu -PassThru -WindowStyle Minimized `
     -RedirectStandardOutput "$d\capture-out.log" -RedirectStandardError "$d\capture-err.log"
Write-Output ("front-end pid={0}  start={1}" -f $p.Id, (Get-Date -Format HH:mm:ss.fff))

$seen = @{}
$childCmd = $null
$deadline = (Get-Date).AddSeconds(45)
while ((Get-Date) -lt $deadline -and -not $childCmd) {
  Start-Sleep -Milliseconds 250
  $procs = Get-CimInstance Win32_Process -ErrorAction SilentlyContinue |
           Where-Object { $_.Name -match 'qemu|emulator|netsim' }
  foreach ($pr in $procs) {
    if (-not $seen.ContainsKey($pr.ProcessId)) {
      $seen[$pr.ProcessId] = $true
      Write-Output ("  NEW {0} pid={1} parent={2} t={3}" -f $pr.Name, $pr.ProcessId, $pr.ParentProcessId, (Get-Date -Format HH:mm:ss.fff))
      if ($pr.ProcessId -ne $p.Id -and $pr.Name -match 'qemu') {
        $childCmd = $pr.CommandLine
        Write-Output ("  >>> CHILD pid={0}" -f $pr.ProcessId)
      }
    }
  }
}

Write-Output "=== CHILD COMMAND LINE ==="
if ($childCmd) {
  $childCmd | Set-Content "$d\phase2-real-cmdline.txt" -Encoding UTF8
  Write-Output $childCmd
} else {
  Write-Output "  no child found"
}

Write-Output "=== front-end log progress (last 12 lines) ==="
Get-Content "$d\capture-out.log" -ErrorAction SilentlyContinue | Select-Object -Last 12 |
  ForEach-Object { Write-Output ("  " + $_.Substring(0,[Math]::Min(200,$_.Length))) }

Write-Output "=== cleanup ==="
Get-CimInstance Win32_Process -ErrorAction SilentlyContinue |
  Where-Object { $_.Name -match 'qemu-system-aarch64|netsimd' } |
  ForEach-Object { Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue }
Start-Sleep -Milliseconds 600
$left = @(Get-CimInstance Win32_Process -ErrorAction SilentlyContinue | Where-Object { $_.Name -match 'qemu-system-aarch64' })
Write-Output ("  remaining: {0}" -f $left.Count)
