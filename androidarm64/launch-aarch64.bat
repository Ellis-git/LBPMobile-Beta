@echo off
set "PATH=C:\Users\pc\AppData\Local\Android\Sdk\emulator\qemu\windows-x86_64;C:\Users\pc\AppData\Local\Android\Sdk\emulator;C:\Users\pc\AppData\Local\Android\Sdk\emulator\lib64;C:\Users\pc\AppData\Local\Android\Sdk\emulator\lib64\qt\lib;C:\Users\pc\AppData\Local\Android\Sdk\emulator\bin64;C:\Users\pc\AppData\Local\Android\Sdk\emulator\lib;%PATH%"
cd /d "C:\Users\pc\AppData\Local\Android\Sdk\emulator"
set "ANDROID_EMULATOR_WAIT_TIME_BEFORE_KILL=86400"
echo START %DATE% %TIME% > "C:\Users\pc\Desktop\LBPMobile-androidfiles\android\qemu-v9-status.log"
"C:\Users\pc\AppData\Local\Android\Sdk\emulator\qemu\windows-x86_64\qemu-system-aarch64.exe" -avd LBPPC_arm64 -avd-arch arm64 -gpu host -memory 2048 -verbose -log-detailed -no-snapshot > "C:\Users\pc\Desktop\LBPMobile-androidfiles\android\manual-aarch64-v9-out.log" 2> "C:\Users\pc\Desktop\LBPMobile-androidfiles\android\manual-aarch64-v9-err.log"
echo EXITCODE=%ERRORLEVEL% %TIME% >> "C:\Users\pc\Desktop\LBPMobile-androidfiles\android\qemu-v9-status.log"
