@echo off
set "PATH=C:\Users\pc\AppData\Local\Android\Sdk\emulator\qemu\windows-x86_64;C:\Users\pc\AppData\Local\Android\Sdk\emulator;C:\Users\pc\AppData\Local\Android\Sdk\emulator\lib64;C:\Users\pc\AppData\Local\Android\Sdk\emulator\lib64\qt\lib;C:\Users\pc\AppData\Local\Android\Sdk\emulator\bin64;C:\Users\pc\AppData\Local\Android\Sdk\emulator\lib;%PATH%"
cd /d "C:\Users\pc\AppData\Local\Android\Sdk\emulator"
echo START %DATE% %TIME% > "C:\Users\pc\Desktop\LBPMobile-androidfiles\android\x86-test-status.log"
"C:\Users\pc\AppData\Local\Android\Sdk\emulator\emulator.exe" -avd LBPPC_x86_64 -gpu host -memory 2048 -verbose > "C:\Users\pc\Desktop\LBPMobile-androidfiles\android\x86-test-out.log" 2> "C:\Users\pc\Desktop\LBPMobile-androidfiles\android\x86-test-err.log"
echo EXITCODE=%ERRORLEVEL% %TIME% >> "C:\Users\pc\Desktop\LBPMobile-androidfiles\android\x86-test-status.log"
