@echo off
set PATH=C:\Users\pc\AppData\Local\Android\Sdk\ndk\28.2.13676358\toolchains\llvm\prebuilt\windows-x86_64\bin
set INCLUDE=C:\Users\pc\Desktop\LBPMobile-androidfiles\android\prefix\include
set LIB=C:\Users\pc\Desktop\LBPMobile-androidfiles\android\prefix\lib
call :build_libmain
goto :eof

:build_libmain
cls
echo Building libmain.so...
clang++.exe --target=x86_64-none-linux-android26 -shared -fPIC -o C:\Users\pc\Desktop\LBPMobile-androidfiles\out\android\gpu\libmain.so C:\Users\pc\Desktop\LBPMobile-androidfiles\src\probe.c -I%INCLUDE% -static-libstdc++ %*
echo.
echo Build complete.
pause
