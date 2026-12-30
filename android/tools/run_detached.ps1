param([string]$Script = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\tools\push_staged_to_avd.ps1')
$cmd = '"C:\Windows\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "' + $Script + '"'
$r = Invoke-CimMethod -ClassName Win32_Process -MethodName Create -Arguments @{ CommandLine = $cmd; CurrentDirectory = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\tools' }
Write-Output ("detached start result=" + $r.ReturnValue + " pid=" + $r.ProcessId)
