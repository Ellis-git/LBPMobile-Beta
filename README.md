# LBPMobile

**LittleBigPlanet 3 on Android — a fork of [LBPPC](https://github.com/emurphy04/LBPPC).**

LBPMobile is an Android port of LBPPC (LittleBigPlanet PC port). It runs the PS4 game's own code directly on your device's processor — a native port, not an emulator. The community servers bring back creating, sharing, and playing levels together, which ended when the original servers shut down.

> **Status:** Working on Android. iOS is not working yet — the source is included in this repo (`ios/`) but the build does not produce a usable app at this time.

---

## Credits

- **[LBPPC](https://github.com/emurphy04/LBPPC)** — this project is a fork of LBPPC, the native LittleBigPlanet 3 PC port by emurphy04. All credit for the original port goes there.
- **[bbcpu](https://github.com/bloodborne-native/bbcpu)** — CPU emulation backbone.
- **[shadPS4](https://github.com/shadps4-emu/shadPS4)** — PS4 kernel and library implementations.
- **[SDL](https://github.com/libsdl-org/SDL)** — cross-platform input, audio, and windowing.
- **[Qt](https://www.qt.io/)** — launcher UI framework.
- **[MoltenVK](https://github.com/KhronosGroup/MoltenVK)** — Vulkan over Metal (used by the iOS build).
- Every dependency vendored in [`third_party/`](third_party/) and [`gpu/third_party/`](gpu/third_party/) — see the [licenses](packaging/windows/licenses/).

---

## Package info

| | |
|---|---|
| **Android package** | `com.lbpmobile.lbp3` |
| **Game folder** | any folder you pick at first launch (the in-app folder picker asks for it) |
| **Game version** | LittleBigPlanet 3 US (CUSA00473) / EU (CUSA00063), v1.28 |
| **Launcher version** | 0.2.1 beta |

You need your own copy of LittleBigPlanet 3 v1.28. Game files are never included in this repo.

---

## Download

Grab the latest release from the [Releases](../../releases) page:

| Asset | Platform | Arch |
|---|---|---|
| `LBPPC-arm64-v8a.apk` | Android | arm64-v8a |
| `LBPPC-x86_64.apk` | Android | x86_64 (emulators) |
| `LBPPC.ipa` | iOS | arm64 — **not working yet** |

---

# Tutorial — install and play (Android)

## What you need

1. **An Android phone or tablet**, Android 8.0 or newer, arm64-v8a (most phones from 2017+).
2. **A file manager with root-free access** — the app asks for "All files access" permission on first run. Any file manager works for extracting the game.
3. **Your own copy of LittleBigPlanet 3 v1.28** — the game files (a `PSARC`/`eboot.bin` set) from the US (CUSA00473) or EU (CUSA00063) disc/PSN package, updated to version 1.28.
4. **A zip/unzip tool** — ZArchiver, RAR, or your file manager's built-in extraction.

## Steps

1. **Download the APK** from the [Releases](../../releases) page. Pick `LBPPC-arm64-v8a.apk` for a real phone, `LBPPC-x86_64.apk` for an emulator.
2. **Install it.** Tap the APK → allow "Install from unknown sources" if asked → Install.
3. **Extract your game files.** Unzip your LBP3 v1.28 copy into a folder of your choice on internal storage, e.g. `Download/lbp3/`. You should see `eboot.bin`, `PSARC` files, and the `sce_sys` folder.
4. **Launch LBPMobile.** On first run the system folder picker opens — navigate to the folder you extracted the game into and select it. The launcher remembers it.
5. **Press Play.** The launcher shows the game booting. First launch takes a while — shaders compile on first run.

## Controls

- Touch controls are on-screen by default. Drag to move the Popit cursor, tap to grab.
- Rebind or disable them in **Extras → Touch pad** in the launcher.

---

# Tutorial — build from source (Android)

## Programs to install

| Program | Why | Where to get it |
|---|---|---|
| **Visual Studio 2022** (with C++ desktop workload) | compiler for the launcher and runtime | https://visualstudio.microsoft.com/downloads/ |
| **CMake 3.21+** | build system | https://cmake.org/download/ |
| **Qt 6.8.3** (Qt Creator + Android kit) | launcher UI + Android build | https://www.qt.io/download-qt-for-open-source |
| **Android Studio** (or command-line SDK) | Android SDK, platform-tools, build-tools | https://developer.android.com/studio |
| **Android NDK r26+** | C/C++ cross-compiler for arm64-v8a | installed through Qt Creator or SDK Manager |
| **Ninja** | build driver (ships with Qt / CMake) | bundled |
| **Vulkan SDK** | shader compilation (glslangValidator) | https://vulkan.lunarg.com/ |
| **Git** | clone the repo | https://git-scm.com/downloads |
| **Python 3.10+** | build scripts (`build_libmain.py`, `add_to_apk.py`) | https://www.python.org/downloads/ |

### Optional, for the Android game runtime

| Program | Why |
|---|---|
| **MSYS2** (`C:\msys64`) | perl/make for OpenSSL and ffmpeg |
| **protoc** | protobuf compilation (ships in `android/host/bin/protoc.exe`) |

## Steps

```powershell
# 1. Clone
git clone https://github.com/Ellis-git/LBPMobile-Beta.git
cd LBPMobile-Beta

# 2. Launcher (Qt)
cd launcher\qt
# Open in Qt Creator, pick the Android arm64 kit, then:
cmake -B build -G Ninja
cmake --build build
# Qt Creator's Android deployment produces the APK

# 3. Game runtime (libmain.so for Android)
python build_libmain.py --arch arm64
# or use the wrapper:
powershell -File run-make-apk.ps1
```

Build outputs land in `androidarm64/out/` (arm64 APK) and `out/android/` (x86_64 APK).

## Troubleshooting the build

- **`cl.exe not found`** — build from a "Developer Command Prompt for VS", or run `vcvars64.bat` first.
- **Qt kit not detected** — in Qt Creator: *Edit → Preferences → Kits*, add the Android arm64 kit from your Qt 6.8.3 install.
- **`glslangValidator not found`** — install the Vulkan SDK and add its `Bin` folder to `PATH`.
- **NDK version mismatch** — Qt 6.8.3 expects NDK r26 or r27; install the exact version Qt Creator asks for.

---

# Tutorial — build from source (iOS) — NOT WORKING YET

The iOS build is included in this repo under [`ios/`](ios/) but does not produce a usable app yet. The instructions below are what exists today, for reference.

## Programs to install

| Program | Why | Path expected |
|---|---|---|
| **LLVM/Clang** | cross compiler emitting Mach-O | `C:\Program Files\LLVM` |
| **iPhoneOS 16.5 SDK** (Theos) | sysroot | `C:\Users\pc\Desktop\ios-toolchain\theos\sdks\iPhoneOS16.5.sdk` |
| **MSYS2** | perl/make for OpenSSL and ffmpeg | `C:\msys64` |
| **CMake** | build system | any |
| **VulkanSDK** | glslangValidator | `C:\VulkanSDK` |
| **MoltenVK** | Vulkan over Metal | vendored in `ios/moltenvk/` |

## Steps (as far as they go)

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File ios\build-game.ps1          # build
powershell -NoProfile -ExecutionPolicy Bypass -File ios\build-game.ps1 -Clean   # from zero
powershell -NoProfile -ExecutionPolicy Bypass -File ios\package.ps1             # .app → .ipa
```

See [`ios/README.md`](ios/README.md) for the full toolchain detail (toolchain file, dependency stamps, gotchas).

---

## Project structure

| Path | What it is |
|---|---|
| [`launcher/`](launcher/) | mobile launcher (Qt/QML UI, settings, theming) |
| [`android/`](android/) | Android build scripts, Java sources, NDK config |
| [`androidarm64/`](androidarm64/) | Android arm64 build outputs and deps |
| [`ios/`](ios/) | iOS cross-build toolchain, scripts, MoltenVK (not working yet) |
| [`src/`](src/) | game runtime source (C) |
| [`gpu/`](gpu/) | GPU backend (Vulkan shim, bbnet, shaders) |
| [`server/`](server/) | community server implementation |
| [`scripts/`](scripts/) | build and utility scripts |
| [`packaging/`](packaging/) | release packaging, licenses |
| [`third_party/`](third_party/) | vendored dependencies |
| [`docs/`](docs/) | documentation |

---

## Troubleshooting

- **"Game files not found"** — reselect the folder in launcher settings; it must contain `eboot.bin` from LBP3 v1.28.
- **App crashes on launch** — make sure you extracted the full game (not a partial copy) and that the folder path has no spaces.
- **Touch controls not responding** — put the device in landscape; toggle the touch pad in Extras.
- **Black screen / shader errors** — delete the app's shader cache and relaunch to recompile.

---

## Contributing

Issues and PRs welcome. Keep changes platform-conditional where appropriate (`#ifdef __ANDROID__` / `#ifdef __APPLE__`).

## License

See [LICENSE](LICENSE) and [LICENSE-GPL-2.0](LICENSE-GPL-2.0). Game assets are not included — bring your own copy of LBP3.
