$cmd = '"C:\msys64\usr\bin\bash.exe" -lc "bash /c/Users/pc/Desktop/LBPMobile-androidfiles/android/tools/fast_restore.sh"'
$r = Invoke-CimMethod -ClassName Win32_Process -MethodName Create -Arguments @{ CommandLine = $cmd; CurrentDirectory = 'C:\Users\pc\Desktop\LBPMobile-androidfiles' }
Write-Output ("fast restore detached result=" + $r.ReturnValue + " pid=" + $r.ProcessId)
