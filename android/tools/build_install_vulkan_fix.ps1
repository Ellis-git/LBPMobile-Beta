$cmd = '"C:\msys64\usr\bin\bash.exe" -lc "bash /c/Users/pc/Desktop/LBPMobile-androidfiles/android/tools/build_install_vulkan_fix.sh"'
$r = Invoke-CimMethod -ClassName Win32_Process -MethodName Create -Arguments @{ CommandLine = $cmd; CurrentDirectory = 'C:\Users\pc\Desktop\LBPMobile-androidfiles' }
Write-Output ("build detached result=" + $r.ReturnValue + " pid=" + $r.ProcessId)
