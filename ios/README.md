# LBPMobile — iOS build (from Windows)

Cross-builds the game for iOS arm64 entirely on Windows: LLVM clang emits Mach-O,
ld64.lld links it, the sysroot is the iPhoneOS 16.5 SDK in the Theos tree, and
Vulkan reaches Metal through MoltenVK. No Xcode and no Mac anywhere in the
compile — a Mac (or a sideload tool) only enters at install time, see below.

## Layout

| Path | What it is |
|---|---|
| `toolchain/ios-arm64.cmake` | cross toolchain: clang / ld64.lld, triple `arm64-apple-ios16.0` |
| `build-game.ps1` | configure + build the app → `ios-build\LBPPC.app` |
| `build-deps.ps1` | cross-builds the dependencies into `prefix/`, one stamp per dep in `stamps/` |
| `build-smoke.ps1` | toolchain smoke test: tiny .app/.dylib, then Mach-O header verification |
| `package.ps1` | `ios-build\LBPPC.app` → `ios-build\LBPPC.ipa` |
| `prefix/` | installed iOS dependencies, reached as `C:\Users\pc\Desktop\ios-prefix` (junction) |
| `hostbin/` | ninja + Apple binutils stubs (ar, ranlib, nm, install_name_tool) that CMake's Darwin rules expect on PATH |
| `moltenvk/` | MoltenVK source tree and `MoltenVK-ios.tar` |
| `apple_avail.c` | `__isPlatformVersionAtLeast` builtins — Apple's compiler-rt does not exist on this toolchain |
| `vulkan_stub.c` | dummy `libvulkan.a` so `find_package(Vulkan)` configures; the runtime loads MoltenVK |
| `smoke/` | the smoke-test CMake project (sources only; its build dir is generated) |

Dependency stamps currently present: boost, ffmpeg, fmt, headers, json, miniupnp,
openssl, protobuf, robin-map, sdl3, xxhash, zlib, zycore, zydis.

## VS Code workflow

Open the repo root in VS Code, then **Terminal → Run Task…** — the build task is
also on `Ctrl+Shift+B`:

| Task | What it does |
|---|---|
| **iOS: build** | configure if needed, then ninja build (default build task) |
| **iOS: configure only** | CMake configure, no compiling |
| **iOS: clean rebuild** | deletes `ios-build/`, configures and builds from zero |
| **iOS: build dependencies** | rebuilds whatever dependency stamps are missing |
| **iOS: package IPA** | .app → .ipa |
| **iOS: build and package IPA** | both, in sequence |

Compiler diagnostics land in the Problems panel with click-through to
`file:line`. CMake Tools is deliberately kept off this project
(`cmake.configureOnOpen: false`): configure only works with `PKG_CONFIG_LIBDIR`
and `PATH` set exactly, which is what the scripts do.

Same thing from a terminal:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File ios\build-game.ps1           # build
powershell -NoProfile -ExecutionPolicy Bypass -File ios\build-game.ps1 -Clean    # from zero
powershell -NoProfile -ExecutionPolicy Bypass -File ios\build-game.ps1 -Target bbgpu
powershell -NoProfile -ExecutionPolicy Bypass -File ios\package.ps1              # .ipa
powershell -NoProfile -ExecutionPolicy Bypass -File ios\build-deps.ps1 -Only sdl3
```

## Prerequisites (paths the toolchain expects)

- LLVM at `C:\Program Files\LLVM`
- iPhoneOS 16.5 SDK at `C:\Users\pc\Desktop\ios-toolchain\theos\sdks\iPhoneOS16.5.sdk`
- Compat headers at `C:\Users\pc\Desktop\ios-compat` — the SDK's libc++ predates
  C++20 `<source_location>`, this shim supplies it
- CMake; MSYS2 at `C:\msys64` (perl/make for OpenSSL and ffmpeg);
  VulkanSDK at `C:\VulkanSDK` (glslangValidator for the shader build)
- `android\host\bin\protoc.exe`, with `msys64\clang64\bin` on PATH for its DLLs
- The junction `C:\Users\pc\Desktop\ios-prefix` → `ios\prefix`:

```powershell
New-Item -ItemType Junction -Path C:\Users\pc\Desktop\ios-prefix `
    -Target C:\Users\pc\Desktop\LBPPC-main\ios\prefix
```

If one of these moves, it is referenced in exactly three places:
`toolchain/ios-arm64.cmake`, `build-game.ps1`, `build-deps.ps1`.

## Installing on a device (no Mac)

- **Sideloadly / AltStore** (both run on Windows): re-sign `LBPPC.ipa` with your
  Apple ID. Free certificate lasts 7 days and needs a weekly re-sign; a paid
  Apple Developer account ($99/yr) gets a year.
- **TrollStore / jailbreak**: fake-sign with `ldid` instead.
- **App Store / TestFlight**: needs `codesign` on macOS or a cloud build
  service — this toolchain compiles and links fine, it just cannot produce
  Apple-trusted signatures.

## Gotchas

- **The `&` is gone.** The folder used to be `ios&ipados`; cmd.exe runs every
  ninja rule through `cmd /C` and `&` splits unquoted paths. It is `ios/` now.
  The `ios-prefix` junction stays on purpose: pkg-config and ffmpeg's `--prefix`
  both need one stable path with no spaces and no `&`.
- **SDL3 dylib ID**: a Windows-side install writes `@rpath\libSDL3.0.dylib`, and
  dyld only resolves the `@rpath/` form — the app would die with "image not
  found" on a device. `build-deps.ps1` rewrites those bytes in place on every
  run.
- **Deployment target is iOS 16.0**, and `apple_avail.c` answers `@available()`
  from that target: anything past 16.0 is conservatively unavailable, so the
  older API path is taken instead of a 16.1+ call on a 16.0 device.
- **No Vulkan loader on device**: `libMoltenVK.a` is linked statically; the
  stub `libvulkan.a` exists only so configure succeeds for the
  `EXCLUDE_FROM_ALL` test targets.
- **Full rebuild time**: the whole game from zero is a long build; incremental
  builds after that are seconds. `-Clean` is the only way back to zero.
