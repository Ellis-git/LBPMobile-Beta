# Qt launcher

Open [CMakeLists.txt](CMakeLists.txt) in Qt Creator. The launcher uses Qt Quick Controls and shares the existing Android settings files with the game. The SDL menu is no longer the Android entry point. Its touch controller code remains in the native game library.

## Qt Creator

Open `launcher/qt/CMakeLists.txt` and choose a Qt 6.8+ kit. If the SDK is not detected, add its qmake under **Preferences > Kits > Qt Versions**, then select the matching desktop or Android kit.

The Qt 6.8.3 SDKs installed in this workspace are under `out/qt-sdk/6.8.3`. The host qmake is `msvc2022_64/bin/qmake.exe`. The Android qmake wrappers are `android_x86_64/bin/qmake.bat` and `android_arm64_v8a/bin/qmake.bat`. Configure the Android SDK and NDK in Qt Creator before selecting an Android kit.

## Build

Install Qt 6.8 or newer with Qt Quick Controls, CMake and a C++ compiler. For Android, install the matching Qt Android kit, a host Qt installation of the same version, the Android SDK and NDK, and a JDK supported by Qt Creator. Select a single-ABI Android kit.

Build the native game libraries first using the existing scripts in `android/`. The Android build scripts use MSYS2 CLANG64 and NDK 28.2.13676358. The x86-64 build uses `android/build-android.sh` and the ARM64 build uses the same script with `LBPPC_ANDROID_ABI=arm64-v8a`. Build the dependencies with `android/build-deps.sh` for the corresponding ABI if needed.

The Qt project looks for these native libraries by default.

| ABI | Game library | SDL library |
| --- | --- | --- |
| x86_64 | `out/android/gpu/libmain.so` | `android/prefix/lib/libSDL3.so` |
| arm64-v8a | `androidarm64/out/gpu/libmain.so` | `androidarm64/prefix/lib/libSDL3.so` |

Override `LBPPC_ANDROID_GAME_LIBRARY` and `LBPPC_ANDROID_SDL_LIBRARY` in the Qt Creator CMake configuration if the libraries are elsewhere. Rebuild the Qt target after rebuilding either library. The Android package includes the libraries and SDL's Java sources.

For a desktop preview, select a desktop Qt kit. Play launches the game on Android only. To run the desktop tests, enable `LBPPC_LAUNCHER_TESTS` in CMake and run CTest. The Quick tests click the tabs and checkbox at their edges.

## Android use

Use Set up to select the game folder and the folder containing `boot-linked.bin` and `content.bin`. The update and DLC paths can also be saved during setup. The game runtime accepts the update path on launch. The DLC path is retained for setup compatibility.

Android may require All files access to read a selected shared-storage folder. The folder picker supports the device's external-storage provider. App-private or inaccessible paths can still be entered manually when appropriate.

Play writes `user/launcher.json`, `lbppc.ini`, `input.ini`, `lbppc.args` and `lbppc.env` under the app's files directory, then starts SDL in a separate Android process. Existing input files are backed up before editing. Named saves are stored under `user/saves`, and removing one moves it to `user/save_backups`.

The ARM64 runtime includes the `bbcpu` x86-64-to-ARM64 translator. The guest code is registered with `bbcpu` and entered through its translated-call interface. Online account and friend sign-in remain unavailable in this build, as in the old Android menu.
