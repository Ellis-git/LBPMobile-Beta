# CMake toolchain: arm64 iOS on a Windows host, using the local LLVM install.
# clang emits Mach-O, ld64.lld links it, llvm-ar/ranlib/strip are the archivers.
# Sysroot: the iPhoneOS SDK extracted into the Theos tree.

set(BB_IOS_HOST_LLVM "C:/Program Files/LLVM/bin")
set(BB_IOS_SYSROOT  "C:/Users/pc/Desktop/ios-toolchain/theos/sdks/iPhoneOS16.5.sdk")

if(NOT EXISTS "${BB_IOS_SYSROOT}/SDKSettings.plist")
    message(FATAL_ERROR "iPhoneOS SDK not found at ${BB_IOS_SYSROOT}")
endif()

set(CMAKE_SYSTEM_NAME iOS)
set(CMAKE_SYSTEM_PROCESSOR arm64)

set(CMAKE_OSX_SYSROOT "${BB_IOS_SYSROOT}" CACHE PATH "iOS sysroot" FORCE)
set(CMAKE_OSX_ARCHITECTURES arm64 CACHE STRING "iOS arch" FORCE)
set(CMAKE_OSX_DEPLOYMENT_TARGET "16.0" CACHE STRING "iOS min version" FORCE)

set(CMAKE_C_COMPILER   "${BB_IOS_HOST_LLVM}/clang.exe")
set(CMAKE_CXX_COMPILER "${BB_IOS_HOST_LLVM}/clang++.exe")
set(CMAKE_AR     "${BB_IOS_HOST_LLVM}/llvm-ar.exe")
set(CMAKE_RANLIB "${BB_IOS_HOST_LLVM}/llvm-ranlib.exe")
set(CMAKE_STRIP  "${BB_IOS_HOST_LLVM}/llvm-strip.exe")
set(CMAKE_NM     "${BB_IOS_HOST_LLVM}/llvm-nm.exe")
set(CMAKE_OBJCOPY "${BB_IOS_HOST_LLVM}/llvm-objcopy.exe")
set(CMAKE_LINKER "${BB_IOS_HOST_LLVM}/ld64.lld.exe")

# CMake's Darwin rules emit Apple-clang spellings (-arch, -miphoneos-version-min) and rely on
# the driver already knowing it targets iOS. On a Windows host clang defaults to
# x86_64-pc-windows-msvc and rejects both, so pin the triple explicitly.
set(BB_IOS_TRIPLE "arm64-apple-ios16.0")
set(CMAKE_C_COMPILER_TARGET   "${BB_IOS_TRIPLE}")
set(CMAKE_CXX_COMPILER_TARGET "${BB_IOS_TRIPLE}")
set(CMAKE_OBJC_COMPILER_TARGET   "${BB_IOS_TRIPLE}")
set(CMAKE_OBJCXX_COMPILER_TARGET "${BB_IOS_TRIPLE}")
set(CMAKE_C_FLAGS_INIT   "-target ${BB_IOS_TRIPLE}")
set(CMAKE_CXX_FLAGS_INIT "-target ${BB_IOS_TRIPLE}")
# SDL3 enables OBJC/OBJCXX (UIKit): those languages get Darwin rules too.
set(CMAKE_OBJC_FLAGS_INIT   "-target ${BB_IOS_TRIPLE}")
set(CMAKE_OBJCXX_FLAGS_INIT "-target ${BB_IOS_TRIPLE}")
# bbcpu's hostcall.S: CMake's Darwin rules would hand the Windows-host clang a
# default x86_64-msvc triple for ASM, so pin the iOS one like the C/C++ flags.
set(CMAKE_ASM_COMPILER      "${BB_IOS_HOST_LLVM}/clang.exe")
set(CMAKE_ASM_COMPILER_TARGET "${BB_IOS_TRIPLE}")
set(CMAKE_ASM_FLAGS_INIT    "-target ${BB_IOS_TRIPLE}")
# The iPhoneOS16.5 SDK's libc++ predates C++20 <source_location>; ios-compat
# (no '&' in the path, cmd.exe runs every build rule) supplies a shim header.
set(CMAKE_C_FLAGS_INIT   "-target ${BB_IOS_TRIPLE} -isystem C:/Users/pc/Desktop/ios-compat")
set(CMAKE_CXX_FLAGS_INIT "-target ${BB_IOS_TRIPLE} -isystem C:/Users/pc/Desktop/ios-compat")
set(CMAKE_EXE_LINKER_FLAGS_INIT   "-target ${BB_IOS_TRIPLE}")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "-target ${BB_IOS_TRIPLE}")
set(CMAKE_MODULE_LINKER_FLAGS_INIT "-target ${BB_IOS_TRIPLE}")

# Compiler checks compile a static library; the link itself is proven by the smoke test
# (a real executable + dylib) and by the final app link.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# (find roots are set at the end of this file: sysroot + dependency prefix)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

# iOS has no /usr outside the sysroot, and everything is a framework or a static lib.
set(CMAKE_SHARED_LIBRARY_SUFFIX ".dylib")
set(CMAKE_EXECUTABLE_SUFFIX "")

# The dependency prefix (ios/prefix, built by build-deps.ps1) is a find root, so
# find_package/find_library reach fmt, SDL3, ffmpeg, ... there under FIND_ROOT_PATH ONLY.
# ios-prefix is a junction to ios/prefix: pkg-config and the link line keep one
# stable path, and cmd.exe-generated build rules (ninja runs every command through
# cmd /C) never see a '&' or a space.
set(BB_IOS_PREFIX "C:/Users/pc/Desktop/LBPMobile-iosfiles/ios/prefix" CACHE PATH "iOS dependency prefix")
set(CMAKE_FIND_ROOT_PATH "${BB_IOS_SYSROOT};${BB_IOS_PREFIX}")
