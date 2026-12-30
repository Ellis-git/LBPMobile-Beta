# LBPPC for Android x86_64 (AVD)

Everything here builds only into `android/` and `out/android/`; the PC's system
and Gradle caches are untouched. Run the scripts from **MSYS2 CLANG64**.

1. `bash android/build-deps.sh` — cross-build the dependencies into
   `android/prefix` with NDK 28.2.13676358 (`-j4`, API 26, static). Stamps in
   `android/stamps` let an interrupted build resume.
2. `bash android/build-android.sh` — configure/build `out/android/gpu/libmain.so`
   (runtime + bbgpu) with CMake's Android toolchain.
3. `bash android/make-apk.sh` — package `out/android/LBPPC.apk` (no Gradle).
4. `python android/prepare_android.py --smoke` for the `--vulkan-only` smoke test,
   or `python android/prepare_android.py` for the full game (runs the same prep
   scripts as `run.py` on the PC, writes runtime files to
   `android/prepared/out/`, and writes `android/files/lbppc.{args,env}`).
5. `./android/boot.ps1`, then `./android/push.ps1 [-SkipGame]`.

The app reads `lbppc.env` (`KEY=VALUE` lines) and `lbppc.args` (one argument per
line) from `/data/data/com.lbpmobile.lbp3/files`; `push.ps1` installs them with
`run-as`. The game dump goes to `/data/local/tmp/lbppc/game`; the prepared
`android/prepared/out/` files go to `/data/local/tmp/lbppc/out`. Android gives
the process no argv/environment, so
`android_args_bootstrap()` in `src/runtime_android_args.c` restores both and
forwards stdout/stderr to logcat under the `LBPPC` tag.

Host objects whose pointers the guest can see are below 1 TiB: on Android
bionic cannot be told to allocate low, so `src/runtime_lowalloc.c` hands them
out of mmap'd chunks between 4 GiB and 30 GiB (Windows/glibc keep their plain
malloc wrappers).
