# LBPMobile

**LittleBigPlanet 3 on your phone — Android and iOS.**

LBPMobile is a mobile port of [LBPPC](https://github.com/emurphy04/LBPPC) (LittleBigPlanet PC port), repackaged for Android and iOS devices. It brings the same native LBP3 experience to mobile with a custom Qt launcher, touch controls, and mobile-first theming.

> **Status:** it's working but not smoothly — expect rough edges, performance quirks, and occasional instability. This is a beta.

---

## Credits

Thanks to the uncharted native port / arm64 architecture based work that this Android port builds on. LBPMobile builds on the shoulders of:

- **[LBPPC](https://github.com/emurphy04/LBPPC)** — the native LittleBigPlanet 3 PC port that this project forks
- **The uncharted native port** — the arm64 architecture work that made mobile builds possible
- **[bbcpu](https://github.com/bloodborne-native/bbcpu)** and the bloodborne-native project — the CPU emulation backbone
- **[shadPS4](https://github.com/shadps4-emu/shadPS4)** — PS4 kernel/library implementations
- **[MoltenVK](https://github.com/KhronosGroup/MoltenVK)** — Vulkan-over-Metal for iOS
- **[SDL](https://github.com/libsdl-org/SDL)** — cross-platform input, audio, and windowing
- **[Qt](https://www.qt.io/)** — the mobile launcher UI framework
- All the open-source dependencies listed in the [licenses](packaging/windows/licenses/) and [third_party](third_party/) directories

Without this community work, LBPMobile wouldn't exist.

---

## What you get

- **Native LBP3 gameplay** on Android (arm64-v8a, x86_64) and iOS (arm64)
- **Custom Qt launcher** with grass-cyan themed buttons, glow effects, light/dark/system theme toggle
- **Touch controls** for on-screen play
- **Community servers** — creating, sharing, and playing levels together (the original servers are gone)
- **Mobile-first UI** — launcher themed for phone screens, not a desktop port

## Package info

| | |
|---|---|
| **Android package** | `com.lbpmobile.lbp3` |
| **Android game folder** | `/storage/emulated/0/Lbp3` |
| **iOS bundle** | `com.lbppc.LBP3` (see [ios/README.md](ios/README.md)) |
| **Game version** | LittleBigPlanet 3 US (CUSA00473) / EU (CUSA00063), v1.28 |
| **Launcher version** | 0.2.1 beta |

---

## Download

Grab the latest release from the [Releases](../../releases) page:

| Asset | Platform | Arch |
|---|---|---|
| `LBPPC-arm64-v8a.apk` | Android | arm64-v8a |
| `LBPPC-x86_64.apk` | Android | x86_64 |
| `LBPPCLauncher.apk` | Android (Qt launcher) | arm64-v8a / x86_64 |
| `LBPPC.ipa` | iOS | arm64 |

You need your own copy of LittleBigPlanet 3 v1.28 extracted to the game folder.

---

## Install

### Android

1. Install `LBPPC-arm64-v8a.apk` (or `LBPPC-x86_64.apk` for emulators) on your device.
2. Extract your LBP3 game files (v1.28) to `/storage/emulated/0/Lbp3`.
3. Launch the app. The Qt launcher will show — pick your settings, then hit Play.

> **Note:** Android requires granting "All files access" so the launcher can read/write the game folder. The in-app folder picker handles this.

### iOS

See [ios/README.md](ios/README.md) for the full cross-build and sideload instructions. Short version:

1. Build the `.ipa` with `ios\package.ps1`.
2. Sideload with Sideloadly, AltStore, or TrollStore (see [iOS README](ios/README.md) for details).
3. Extract your LBP3 game files to the app's Documents folder.

---

## Build from source

### Prerequisites

**Android:**
- Qt 6.8.3 SDK (desktop + Android kits)
- Android NDK + SDK (via Qt Creator or command line)
- CMake, Ninja, a C/C++ toolchain (MSVC on Windows, clang elsewhere)
- Vulkan SDK (for shader compilation)

**iOS (cross-compiled from Windows — no Mac needed):**
- LLVM (`C:\Program Files\LLVM`)
- iPhoneOS 16.5 SDK (Theos tree)
- MSYS2, CMake, VulkanSDK
- See [ios/README.md](ios/README.md) for exact paths

### Android build

```powershell
# Launcher (Qt)
cd launcher\qt
# Configure with Qt 6.8.3 Android kit, then build
cmake -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=<android-toolchain>
cmake --build build

# Game runtime
powershell -File android\build-android.sh    # or the .ps1 equivalents
```

### iOS build

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File ios\build-game.ps1           # build
powershell -NoProfile -ExecutionPolicy Bypass -File ios\build-game.ps1 -Clean    # from zero
powershell -NoProfile -ExecutionPolicy Bypass -File ios\package.ps1              # .ipa
```

### Package

```powershell
# Android APK
powershell -File run-make-apk.ps1

# iOS IPA
powershell -NoProfile -ExecutionPolicy Bypass -File ios\package.ps1
```

---

## Project structure

| Path | What it is |
|---|---|
| [`launcher/qt/`](launcher/qt/) | Qt mobile launcher (QML UI, settings, theming) |
| [`launcher/assets/`](launcher/assets/) | Launcher icons, wordmark (`lbpm.png`), fonts |
| [`android/`](android/) | Android build scripts, Java sources, NDK config |
| [`androidarm64/`](androidarm64/) | Android arm64 build outputs and deps |
| [`ios/`](ios/) | iOS cross-build toolchain, scripts, MoltenVK |
| [`ios-build/`](ios-build/) | iOS build output (`.app`, `.ipa`) |
| [`src/`](src/) | Game runtime source (C) |
| [`gpu/`](gpu/) | GPU backend (Vulkan shim, bbnet, shaders) |
| [`server/`](server/) | Community server implementation |
| [`scripts/`](scripts/) | Build and utility scripts |
| [`packaging/`](packaging/) | Release packaging (Windows, licenses) |
| [`third_party/`](third_party/) | Vendored dependencies |
| [`docs/`](docs/) | Documentation |

---

## Theming / Appearance

The Qt launcher supports:

- **Light / Dark / System** theme toggle (follows device setting by default)
- **Grass cyan** accent (`#2fe0b8`) with glow/aura on buttons (via `MultiEffect` shadow)
- **Button colour presets** and **gradient** options in Appearance settings
- **Ocean** blue-dark theme variant

Settings are stored per-user in the launcher's config directory.

---

## Troubleshooting

- **App crashes on launch** — make sure the game folder (`/storage/emulated/0/Lbp3`) contains the extracted LBP3 v1.28 files.
- **"Game files not found"** — re-check the folder path in launcher settings.
- **Touch controls not responding** — ensure the game is in landscape; toggle the touch pad in Extras settings.
- **iOS install fails** — re-sign the `.ipa` with your Apple ID (Sideloadly/AltStore); free certs last 7 days.

---

## Contributing

Issues and PRs welcome. The Android launcher lives in [`launcher/qt/`](launcher/qt/) — QML + C++. The runtime is C. Keep changes platform-conditional where appropriate (`#ifdef __ANDROID__` / `#ifdef __APPLE__`).

---

## License

See [LICENSE](LICENSE) and [LICENSE-GPL-2.0](LICENSE-GPL-2.0). Game assets are not included — bring your own copy of LBP3.

---

*LBPMobile — it's working but not smoothly.* ✨
