# LBPMobile — LittleBigPlanet 3 for iOS

Unofficial iOS port of **LBPPC** — LittleBigPlanet 3 running natively on arm64
devices (iOS 16+, iPhone and iPad). This repository is a fork of
[emurphy04/LBPPC](https://github.com/emurphy04/LBPPC) carrying the iOS
source tree.

## Status

- Current version: **2.1** (signed IPA published under Releases)
- **Untested on a real iPhone / iPad** — no physical-device test has been
  performed yet. Everything here is what the toolchain produces, not what a
  device has confirmed.
- Sideload-installable (AltStore / Sideloadly / LiveContainer). Not
  App-Store-ready — see below.

## Results 

- Install ipa on iPhone/ipad: passed✅️
- Gameplay: untested❌️
- The Pod: untested❌️ (passed on Android✅️)
- local/online co-op: untested❌️
- community levels: untested❌️
- Launcher Ui: It needs Fix🔨
- DLC: untested❌️
- 60fps: untested❌️

## Why there is no macOS or MacBook in this project

**I'm too poor to afford an iPhone and MacBook (#_-) and running MACOS as a virtual machine lags my PC.**

So the whole game is cross-built on Windows with an unofficial toolchain
instead — LLVM clang targeting `arm64-apple-ios16.0`, the theos iPhoneOS SDK,
MoltenVK for Vulkan→Metal, and ad-hoc zsign signing instead of Apple's
`codesign`. The IPA installs through sideload tools only; App Store /
TestFlight would need Apple-trusted signatures created on macOS.

## What you actually need to build

- Windows 10/11 PC
- **LLVM** (clang/ld64.lld) — expected at `C:\Program Files\LLVM`
- **theos iPhoneOS 16.5 SDK**
- **CMake + Ninja**
- **MSYS2** (`perl` and `make`, used while building OpenSSL and FFmpeg)
- **VulkanSDK** (`glslangValidator` for the shader build)
- **iOS compat headers** — small C++20 shims the older SDK's libc++ lacks
- **Dependency sources** (protobuf, OpenSSL, FFmpeg, SDL3, Boost headers,
  fmt, zlib, zydis …) plus a host **`protoc`**
- An Apple ID or sideload tool for installing (free certificates expire every
  7 days; LiveContainer needs no certificate at all)

## How to build

From the repository root, in PowerShell:

```powershell
# 1. cross-build the dependencies into ios\prefix
powershell -NoProfile -ExecutionPolicy Bypass -File ios\build-deps.ps1

# 2. build the app  ->  ios-build\LBPPC.app
powershell -NoProfile -ExecutionPolicy Bypass -File ios\build-game.ps1

# 3. package        ->  ios-build\LBPPC.ipa
powershell -NoProfile -ExecutionPolicy Bypass -File ios\package.ps1

# 4. sign ad-hoc
zsign -a -o ios-build\LBPPC-signed.ipa ios-build\LBPPC.ipa
```

Use `-Clean` on `build-game.ps1` for a from-zero rebuild. Incremental builds
after the first one take seconds; the full build is long.

Install the signed IPA with **AltStore, Sideloadly, or LiveContainer**.

## Repository layout

| Folder | What it is |
|---|---|
| `src/` | Core game/runtime source (C) with the platform compatibility layers |
| `gpu/` | Graphics stack: Vulkan/DX translation, shader pipelines, |
| `launcher/` | Launcher UI (QT&QML) — fonts, language files, touch assets, the globe logo |
| `ios/` | The iOS cross-build: toolchain file, dependency builder, app builder, IPA packager |
| `third_party/` | Vendored libraries (LibAtrac9 audio codec, stb image) |
| `docs/` | Design notes, release and support documentation |
| `scripts/` | Helper scripts for builds and runtime behaviour |
| `tools/` | Developer tools — code generators, capability probes |
| `tests/` | Test suite |
| `server/` | Server-side pieces |
| `packaging/` | Packaging configs and default input settings |
| `patches/` | Patch definitions |

## Credits

- **[LBPPC](https://github.com/emurphy04/LBPPC)** by emurphy04 — the original
  "LittleBigPlanet 3 running natively on PC" project this port is forked from.
- **SDL**, **MoltenVK / Vulkan**, **FFmpeg**, **OpenSSL**, **Boost**,
  **protobuf**, **Dear ImGui**, **FSR**, and the other dependencies built by
  `ios/build-deps.ps1`.
- LittleBigPlanet is a trademark of Media Molecule / Sony Interactive
  Entertainment. This is an unofficial, non-commercial fan project and is not
  affiliated with or endorsed by either.

## License

See [LICENSE](LICENSE) and [LICENSE-GPL-2.0](LICENSE-GPL-2.0).
