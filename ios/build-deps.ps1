# Cross-build LBPPC's dependencies for iOS arm64 (LLVM clang + the iPhoneOS SDK).
#
# Mirrors android/build-deps.sh: sources come from android/src, everything is built
# into ios/build-deps and installed into ios/prefix, one stamp per dependency so an
# interrupted run resumes. Jobs at four (4 cores / 16 GiB).
#
#   powershell -File build-deps.ps1            # all missing deps
#   powershell -File build-deps.ps1 -Only fmt  # one dep
param([string[]]$Only = @())
# Continue, not Stop: every native call below checks $LASTEXITCODE and throws on
# failure. With Stop, a C compiler warning piped through 2>&1 becomes a terminating
# NativeCommandError mid-build (killed ffmpeg make after its first -Wuninitialized).
$ErrorActionPreference = "Continue"
# powershell -File passes "fmt,headers" as one string: split it.
$Only = @($Only | ForEach-Object { $_ -split ',' } | Where-Object { $_ -ne "" })

$ROOT     = "C:\Users\pc\Desktop\LBPPC-main"
$SRC      = "$ROOT\android\src"
# ios/prefix directly - no ios-prefix junction: that link stopped being traversable
# ("untrusted mount point"), and the real path has no spaces and no '&' anyway,
# which is all pkg-config and ffmpeg's config.sh ever needed it for.
$PREFIX   = "$ROOT\ios\prefix"
$BUILD    = "$ROOT\ios\build-deps"
$STAMPS   = "$ROOT\ios\stamps"
$TOOLCHAIN= "$ROOT\ios\toolchain\ios-arm64.cmake"
$SDK      = "C:\Users\pc\Desktop\ios-toolchain\theos\sdks\iPhoneOS16.5.sdk"
$LLVM     = "C:\Program Files\LLVM\bin"
$TRIPLE   = "arm64-apple-ios16.0"
$JOBS     = 4
$BOOST_INC = "$ROOT\android\prefix\include"   # shared header-only Boost 1.92
$BOOST_INC_U = ($BOOST_INC -replace '\\','/')  # forward slashes: '\' is an escape in CMake

foreach ($d in @($PREFIX, "$PREFIX\lib\pkgconfig", $BUILD, $STAMPS)) {
    New-Item -ItemType Directory -Force -Path $d | Out-Null
}
# Apple binutils CMake's Darwin rules look for (stubs built from hostbin/apple_tool_stub.c).
$env:PATH = "$ROOT\ios\hostbin;$env:PATH"
# bash -c (not -l: a login shell would reset PATH and lose the compiler): MSYS2's
# perl/make plus LLVM's clang must be reachable inside every bash invocation.
# No double quotes anywhere in a bash -c argument: Windows PowerShell 5.1 does not
# escape them, bash would see a truncated command and exit 0 silently.
# ios-toolchain/hostbin first: sh wrappers that turn ar/ranlib/nm into the LLVM
# tools (GNU ranlib rejects Apple's -c and GNU ar writes a SysV archive index that
# ld64 cannot read). The path has no spaces and no '&'.
$bashEnv = 'export PATH=/c/Users/pc/Desktop/ios-toolchain/hostbin:/c/Program\ Files/LLVM/bin:/c/msys64/usr/bin:/c/msys64/mingw64/bin:$PATH; '

function have($name) { Test-Path "$STAMPS\$name" }
function done_($name) { New-Item -ItemType File -Force -Path "$STAMPS\$name" | Out-Null; Write-Output "== done: $name" }
function want($name) { ($Only.Count -eq 0) -or ($Only -contains $name) }

# CMake configure/build/install for a target dependency (iOS toolchain, static).
function cmake_dep([string]$name, [string]$src, [string[]]$extra) {
    if (-not (want $name)) { return }
    if (have $name) { Write-Output "== skip: $name"; return }
    Write-Output "== build: $name"
    $cmakeArgs = @("-S", $src, "-B", "$BUILD\$name", "-G", "Ninja",
        "-DCMAKE_TOOLCHAIN_FILE=$TOOLCHAIN",
        "-DCMAKE_BUILD_TYPE=Release",
        "-DCMAKE_INSTALL_PREFIX=$PREFIX",
        "-DCMAKE_POSITION_INDEPENDENT_CODE=ON",
        "-DBUILD_SHARED_LIBS=OFF",
        "-DCMAKE_INSTALL_NAME_TOOL=$ROOT\ios\hostbin\install_name_tool.exe") + $extra
    & cmake @cmakeArgs
    if ($LASTEXITCODE -ne 0) { throw "cmake configure failed: $name" }
    & cmake --build "$BUILD\$name" -j $JOBS
    if ($LASTEXITCODE -ne 0) { throw "cmake build failed: $name" }
    & cmake --install "$BUILD\$name"
    if ($LASTEXITCODE -ne 0) { throw "cmake install failed: $name" }
    done_ $name
}

# --- headers and hand-written package files (no compiler needed) -------------
if ((want "headers") -and -not (have "headers")) {
    Copy-Item -Recurse -Force "$SRC\vulkan-headers\include\vulkan" "$PREFIX\include\"
    Copy-Item -Recurse -Force "$SRC\vulkan-headers\include\vk_video" "$PREFIX\include\"
    Copy-Item -Force "$SRC\vma\include\vk_mem_alloc.h" "$PREFIX\include\"
    Copy-Item -Force "$SRC\xxhash\xxhash.h" "$PREFIX\include\"
    $pc = @"
prefix=$PREFIX
includedir=`${prefix}/include
libdir=`${prefix}/lib
Name: xxhash
Description: xxHash
Version: 0.8.3
Cflags: -I`${includedir}
Libs: -L`${libdir} -lxxhash
"@
    Set-Content -Path "$PREFIX\lib\pkgconfig\libxxhash.pc" -Value $pc
    done_ "headers"
}

# --- xxhash: one C file into a static lib ------------------------------------
if ((want "xxhash") -and -not (have "xxhash")) {
    Write-Output "== build: xxhash"
    & "C:\Program Files\LLVM\bin\clang.exe" "--target=$TRIPLE" -isysroot $SDK -O2 -fPIC -c "$SRC\xxhash\xxhash.c" -o "$BUILD\xxhash.o"
    if ($LASTEXITCODE -ne 0) { throw "xxhash compile failed" }
    New-Item -ItemType Directory -Force -Path "$BUILD\xxhash" | Out-Null
    Move-Item -Force "$BUILD\xxhash.o" "$BUILD\xxhash\xxhash.o"
    & "C:\Program Files\LLVM\bin\llvm-ar.exe" rcs "$PREFIX\lib\libxxhash.a" "$BUILD\xxhash\xxhash.o"
    done_ "xxhash"
}

# --- boost: header-only, config file pointing at the shared header tree ------
if ((want "boost") -and -not (have "boost")) {
    Write-Output "== stage: boost"
    $cfgDir = "$PREFIX\lib\cmake\Boost-1.92.0"
    New-Item -ItemType Directory -Force -Path $cfgDir | Out-Null
    $cfg = @"
# Header-only Boost for the iOS cross build: portable headers from this PC.
set(Boost_FOUND TRUE)
set(Boost_VERSION 1.92.0)
set(Boost_INCLUDE_DIRS "$BOOST_INC_U")
foreach(target Boost::headers Boost::boost)
  if(NOT TARGET `${target})
    add_library(`${target} INTERFACE IMPORTED)
    set_property(TARGET `${target} PROPERTY INTERFACE_INCLUDE_DIRECTORIES "$BOOST_INC_U")
  endif()
endforeach()
"@
    Set-Content -Path "$cfgDir\BoostConfig.cmake" -Value $cfg
    $cfgv = @"
set(PACKAGE_VERSION "1.92.0")
if(PACKAGE_VERSION VERSION_LESS PACKAGE_FIND_VERSION)
  set(PACKAGE_VERSION_COMPATIBLE FALSE)
else()
  set(PACKAGE_VERSION_COMPATIBLE TRUE)
  if(PACKAGE_VERSION VERSION_EQUAL PACKAGE_FIND_VERSION)
    set(PACKAGE_VERSION_EXACT TRUE)
  endif()
endif()
"@
    Set-Content -Path "$cfgDir\BoostConfigVersion.cmake" -Value $cfgv
    done_ "boost"
}

# --- libraries with a CMake install ------------------------------------------
cmake_dep "fmt"       "$SRC\fmt"             @("-DFMT_DOC=OFF", "-DFMT_TEST=OFF", "-DFMT_INSTALL=ON")
cmake_dep "zlib"      "$SRC\zlib"            @("-DZLIB_BUILD_EXAMPLES=OFF")
cmake_dep "zycore"    "$SRC\zydis\dependencies\zycore" @("-DZYCORE_BUILD_SHARED_LIB=OFF", "-DZYCORE_BUILD_EXAMPLES=OFF", "-DZYCORE_BUILD_TESTS=OFF")
cmake_dep "zydis"     "$SRC\zydis"           @("-DZYDIS_BUILD_TOOLS=OFF", "-DZYDIS_BUILD_EXAMPLES=OFF", "-DZYDIS_BUILD_SHARED_LIB=OFF", "-DZYDIS_INSTALL=ON")
cmake_dep "robin-map" "$SRC\robin-map"       @("-DTSL_ROBIN_MAP_BUILD_EXAMPLES=OFF", "-DTSL_ROBIN_MAP_BUILD_TESTS=OFF")
cmake_dep "json"      "$SRC\nlohmann-json"   @("-DJSON_BuildTests=OFF", "-DJSON_Install=ON")
cmake_dep "miniupnp"  "$SRC\miniupnp\miniupnpc" @("-DUPNPC_BUILD_STATIC=ON", "-DUPNPC_BUILD_SHARED=OFF", "-DUPNPC_BUILD_TESTS=OFF", "-DUPNPC_BUILD_SAMPLE=OFF", "-DUPNPC_BUILD_SAMPLE5=OFF")
cmake_dep "sdl3"      "$SRC\sdl3"            @("-DSDL_SHARED=OFF", "-DSDL_STATIC=ON", "-DSDL_TESTS=OFF", "-DSDL_EXAMPLES=OFF", "-DSDL_INSTALL=ON", "-DSDL_INSTALL_TESTS=OFF",
    # availability builtins (__isPlatformVersionAtLeast): Apple's compiler-rt is absent here
    "-DCMAKE_SHARED_LINKER_FLAGS=-Wl,-force_load,$($PREFIX -replace '\\','/')/lib/libapple_avail.a")

# The Windows-side link/install writes the dylib ID with a backslash
# (@rpath\libSDL3.0.dylib); dyld only resolves the '@rpath/' form, so on a real
# device the game would die with "image not found". Rewrite the ID bytes in
# place. Runs on every invocation (idempotent) because the sdl3 stamp above
# skips the rebuild that originally produced the bad bytes.
foreach ($dylib in @("$PREFIX\lib\libSDL3.0.dylib", "$PREFIX\lib\libSDL3.dylib")) {
    if (Test-Path $dylib) {
        $b = [System.IO.File]::ReadAllBytes($dylib)
        $bad = [System.Text.Encoding]::ASCII.GetBytes('@rpath\')
        $good = [System.Text.Encoding]::ASCII.GetBytes('@rpath/')
        $changed = $false
        for ($i = 0; $i -le $b.Length - $bad.Length; $i++) {
            $ok = $true
            for ($j = 0; $j -lt $bad.Length; $j++) { if ($b[$i + $j] -ne $bad[$j]) { $ok = $false; break } }
            if ($ok) { for ($j = 0; $j -lt $good.Length; $j++) { $b[$i + $j] = $good[$j] }; $changed = $true; $i += $bad.Length - 1 }
        }
        if ($changed) { [System.IO.File]::WriteAllBytes($dylib, $b); Write-Output "== fixed: @rpath/ in $dylib" }
    }
}

# Static SDL3: pkg-config's default (non-static) query - which is what
# pkg_check_modules(PkgConfig::SDL3) runs - omits Libs.private, and that is
# where a static sdl3.pc keeps the Apple frameworks the final link needs.
# Fold them into Libs (idempotent: skipped once the Libs line has a framework).
$pcPath = "$PREFIX\lib\pkgconfig\sdl3.pc"
if (Test-Path $pcPath) {
    $pcLines = Get-Content $pcPath
    $libsIdx = -1; $privIdx = -1
    for ($i = 0; $i -lt $pcLines.Count; $i++) {
        if ($pcLines[$i] -like 'Libs:*')       { $libsIdx = $i }
        if ($pcLines[$i] -like 'Libs.private:*') { $privIdx = $i }
    }
    if ($libsIdx -ge 0 -and $privIdx -ge 0 -and $pcLines[$libsIdx] -notmatch '-framework' -and $pcLines[$privIdx] -match '\S') {
        $priv = ($pcLines[$privIdx] -replace '^Libs\.private:\s*', '').Trim()
        $pcLines[$libsIdx] = $pcLines[$libsIdx].TrimEnd() + ' ' + $priv
        $pcLines[$privIdx] = 'Libs.private:'
        Set-Content -Path $pcPath -Value $pcLines
        Write-Output "== fixed: folded Libs.private frameworks into Libs in sdl3.pc"
    }
}

# --- protobuf: target library only; the host protoc comes from android/host --
cmake_dep "protobuf" "$SRC\protobuf\cmake" @(
    "-Dprotobuf_BUILD_TESTS=OFF", "-Dprotobuf_BUILD_SHARED_LIBS=OFF", "-Dprotobuf_BUILD_PROTOC_BINARIES=OFF")

# --- OpenSSL: ios64 target defined in Configurations/15-ios.conf -------------
if ((want "openssl") -and -not (have "openssl")) {
    Write-Output "== build: openssl"
    $osrc = "$BUILD\openssl-source"
    if (-not (Test-Path "$osrc\Configure")) {
        if (Test-Path $osrc) { Remove-Item -Recurse -Force $osrc }
        Copy-Item -Recurse "$SRC\openssl" $osrc
        # The tree carries objects from the Android build: they must not survive.
        Get-ChildItem $osrc -Recurse -Include *.o, *.a, Makefile, configdata.pm -File |
            Remove-Item -Force -ErrorAction SilentlyContinue
    }
    $env:PATH = "$LLVM;$env:PATH"
    $env:SYSROOT = $SDK
    & "C:\msys64\usr\bin\bash.exe" -c "$bashEnv cd '$($osrc -replace '\\','/')' && ./Configure lbppc-ios64 no-shared no-tests no-asm --prefix='C:/Users/pc/Desktop/LBPPC-main/ios/prefix' --openssldir='C:/Users/pc/Desktop/LBPPC-main/ios/prefix/ssl'" 2>&1 | ForEach-Object { "$_" }
    if ($LASTEXITCODE -ne 0) { throw "openssl Configure failed" }
    & "C:\msys64\usr\bin\bash.exe" -c "$bashEnv cd '$($osrc -replace '\\','/')' && make -j$JOBS" 2>&1 | ForEach-Object { "$_" } | Select-Object -Last 30
    if ($LASTEXITCODE -ne 0) { throw "openssl make failed" }
    & "C:\msys64\usr\bin\bash.exe" -c "$bashEnv cd '$($osrc -replace '\\','/')' && make install_sw" 2>&1 | ForEach-Object { "$_" } | Select-Object -Last 10
    if ($LASTEXITCODE -ne 0) { throw "openssl install failed" }
    done_ "openssl"
}

# --- FFmpeg: only the H.264 and MP3 pieces the runtime uses ------------------
if ((want "ffmpeg") -and -not (have "ffmpeg")) {
    Write-Output "== build: ffmpeg"
    $fsrc = "$SRC\ffmpeg"
    $clangShort = "C:/PROGRA~1/LLVM/bin/clang.exe"
    $clangxxShort = "C:/PROGRA~1/LLVM/bin/clang++.exe"
    $arShort = "C:/PROGRA~1/LLVM/bin/llvm-ar.exe"
    $ranlibShort = "C:/PROGRA~1/LLVM/bin/llvm-ranlib.exe"
    $nmShort = "C:/PROGRA~1/LLVM/bin/llvm-nm.exe"
    $sdkU = ($SDK -replace '\\','/')
    # ffmpeg writes --prefix unquoted into ffbuild/config.sh and sources it, so the
    # value must hold no spaces and no '&'. ios/prefix does (no junction needed).
    $prefixU = ($PREFIX -replace '\\','/')
    # The tree is shared with the Android builds: clean its objects first.
    & "C:\msys64\usr\bin\bash.exe" -c "$bashEnv cd '$($fsrc -replace '\\','/')' && (test -f Makefile && make distclean || true) && rm -f *.o */*.o" 2>&1 | Select-Object -Last 5
    $cc = "$clangShort --target=$TRIPLE -isysroot $sdkU"
    $cxx = "$clangxxShort --target=$TRIPLE -isysroot $sdkU"
    & "C:\msys64\usr\bin\bash.exe" -c "$bashEnv cd '$($fsrc -replace '\\','/')' && ./configure --prefix='$prefixU' --target-os=darwin --arch=aarch64 --cpu=armv8-a --enable-cross-compile --cc='$cc' --cxx='$cxx' --ar='$arShort' --ranlib='$ranlibShort' --nm='$nmShort' --disable-shared --enable-static --enable-pic --disable-asm --disable-x86asm --disable-inline-asm --disable-debug --enable-small --extra-cflags='-fPIC' --extra-cxxflags='-fPIC' --disable-everything --enable-decoder=h264,mp3 --enable-parser=h264,mpegaudio --enable-demuxer=mov,mp3,mpegts --enable-protocol=file --disable-programs --disable-doc --disable-network --disable-autodetect" 2>&1 | Select-Object -Last 25
    if ($LASTEXITCODE -ne 0) { throw "ffmpeg configure failed" }
    & "C:\msys64\usr\bin\bash.exe" -c "$bashEnv cd '$($fsrc -replace '\\','/')' && make -j$JOBS" 2>&1 | Select-Object -Last 15
    if ($LASTEXITCODE -ne 0) { throw "ffmpeg make failed" }
    & "C:\msys64\usr\bin\bash.exe" -c "$bashEnv cd '$($fsrc -replace '\\','/')' && make install" 2>&1 | Select-Object -Last 8
    if ($LASTEXITCODE -ne 0) { throw "ffmpeg install failed" }
    done_ "ffmpeg"
}

Write-Output "Dependencies installed in $PREFIX"
Get-ChildItem "$PREFIX\lib\pkgconfig" -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Name
