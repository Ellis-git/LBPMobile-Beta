@echo off
setlocal
:: Build the NEW Qt launcher APK (package com.lbpmobile.lbp3) for Android x86_64.
:: Qt 6.8.3 Android kit + NDK 28.2, game libs from out/android/gpu + android/prefix.
set QTROOT=C:\Users\pc\Desktop\LBPPC-main\out\qt-sdk\6.8.3
set SRC=C:\Users\pc\Desktop\LBPMobile-androidfiles\launcher\qt
set BLD=C:\Users\pc\Desktop\LBPMobile-androidfiles\out\qt-launcher-x86_64
set SDK=%LOCALAPPDATA%\Android\Sdk
set NDK=%SDK%\ndk\28.2.13676358
set HOSTQT=%QTROOT%\msvc2022_64

echo == configure
call "%QTROOT%\android_x86_64\bin\qt-cmake.bat" -S "%SRC%" -B "%BLD%" -G Ninja ^
  -DANDROID_ABI=x86_64 ^
  -DANDROID_PLATFORM=android-26 ^
  -DANDROID_SDK_ROOT="%SDK%" ^
  -DANDROID_NDK_ROOT="%NDK%" ^
  -DQT_HOST_PATH="%HOSTQT%" ^
  -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 (
  echo CONFIG_FAILED
  exit /b 1
)
echo == build
cmake --build "%BLD%" -j 4
if errorlevel 1 (
  echo BUILD_FAILED
  exit /b 1
)
echo == BUILD DONE
exit /b 0
