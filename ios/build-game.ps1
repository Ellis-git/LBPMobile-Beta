# Configure and build the bbgpu game library + iOS app executable for arm64 iOS.
#
#   powershell -File build-game.ps1           # configure (if needed) + build
#   powershell -File build-game.ps1 -ConfigureOnly
#   powershell -File build-game.ps1 -Target bbgpu   # one ninja target
param([switch]$ConfigureOnly, [string]$Target = "", [switch]$Clean)
$ErrorActionPreference = "Stop"
    $ROOT     = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
# ios-prefix is a junction to ios/prefix (one stable path for pkg-config and the
# link line); ios-build is the plain build directory - no '&' anywhere in a path
# that cmd.exe-generated ninja rules see.
$PREFIX   = "$ROOT\ios\prefix"
$BUILD    = "$ROOT\ios-build"
$TOOLCHAIN= "$ROOT\ios\toolchain\ios-arm64.cmake"
$HOSTBIN  = "$ROOT\ios\hostbin"
$PROTOC   = "$ROOT\android\host\bin\protoc.exe"

# pkg-config must only see the iOS prefix (no mingw/system packages), and the
# Apple tool stubs + LLVM + glslangValidator must be on PATH. clang64\bin carries
# libc++.dll, without which android/host/bin/protoc.exe exits 0xC0000135.
$env:PKG_CONFIG_LIBDIR = "$PREFIX\lib\pkgconfig"
$env:PKG_CONFIG_PATH   = "$PREFIX\lib\pkgconfig"
$env:PATH = "$HOSTBIN;C:\Program Files\LLVM\bin;C:\VulkanSDK\Bin;C:\msys64\clang64\bin;$env:PATH"

if ($Clean -and (Test-Path $BUILD)) { Remove-Item -Recurse -Force $BUILD }

if ($Clean -or -not (Test-Path "$BUILD\CMakeCache.txt")) {
    Write-Output "== configure"
    & cmake -S "$ROOT\gpu" -B $BUILD -G Ninja `
        "-DCMAKE_TOOLCHAIN_FILE=$TOOLCHAIN" `
        "-DCMAKE_BUILD_TYPE=Release" `
        "-DCMAKE_PREFIX_PATH=$PREFIX" `
        "-DCMAKE_INSTALL_NAME_TOOL=$HOSTBIN\install_name_tool.exe" `
        "-DBB_HOST_PROTOC=$PROTOC" `
        "-DBB_LTO=OFF" `
        "-DVulkan_INCLUDE_DIR=$PREFIX/include" `
        "-DVulkan_LIBRARY=$PREFIX/lib/libvulkan.a" `
        "-DCMAKE_BUILD_WITH_INSTALL_RPATH=ON" `
        "-DCMAKE_INSTALL_RPATH=@executable_path/Frameworks"
    if ($LASTEXITCODE -ne 0) { throw "cmake configure failed" }
}
if ($ConfigureOnly) { exit 0 }

Write-Output "== build"
$buildArgs = @("--build", $BUILD, "-j", "4")
if ($Target -ne "") { $buildArgs += @("--target", $Target) }
& cmake @buildArgs
if ($LASTEXITCODE -ne 0) { throw "cmake build failed" }
Write-Output "== done"
