@echo off
setlocal
set PATH=C:\msys64\usr\bin;C:\msys64\clang64\bin;C:\Users\pc\AppData\Local\Android\Sdk\ndk\28.2.13676358\toolchains\llvm\prebuilt\windows-x86_64\bin

C:\msys64\usr\bin\bash.exe --login -c "
export PATH='/c/msys64/clang64/bin:/c/Users/pc/AppData/Local/Android/Sdk/ndk/28.2.13676358/toolchains/llvm/prebuilt/windows-x86_64/bin:$PATH'
cd /c/Users/pc/Desktop/LBPMobile-androidfiles
export LBPPC_ANDROID_ABI=arm64-v8a
export LBPPC_ANDROID_BUILD_DIR=/c/Users/pc/Desktop/LBPMobile-androidfiles/androidarm64/out/gpu
./android/build-android.sh
./android/make-apk.sh
"

if exist "androidarm64\out\LBPPC-arm64-v8a.apk" (
    copy /y "androidarm64\out\LBPPC-arm64-v8a.apk" "C:\Users\pc\Desktop\LBPMobile-arm64-v8a.apk"
    echo Successfully copied LBPMobile-arm64-v8a.apk to Desktop!
) else (
    echo ARM64 APK build did not produce output.
)
pause
