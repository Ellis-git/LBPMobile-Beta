#!/usr/bin/env bash
# Package the Android x86_64 APK without Gradle: aapt2 for the manifest, javac+d8
# for SDLActivity, and apksigner with a local debug key. Run from MSYS2 CLANG64
# after build-android.sh. Everything is written under out/android/.
set -euo pipefail
ROOT=$(cd -- "$(dirname -- "$0")/.." && pwd)
WIN_ROOT=$(cygpath -m "$ROOT")
ABI="${LBPPC_ANDROID_ABI:-x86_64}"
case "$ABI" in
    x86_64)
        PREFIX="$ROOT/android/prefix"
        DEFAULT_GPU="$ROOT/out/android/gpu"
        ;;
    arm64-v8a)
        PREFIX="$ROOT/androidarm64/prefix"
        DEFAULT_GPU="$ROOT/androidarm64/out/gpu"
        ;;
    *) echo "Unsupported Android ABI: $ABI" >&2; exit 1 ;;
esac
GPU="${LBPPC_ANDROID_BUILD_DIR:-$DEFAULT_GPU}"
if [[ $ABI == arm64-v8a ]]; then OUTPUT="$ROOT/androidarm64/out"; else OUTPUT="$ROOT/out/android"; fi
BUILD="$OUTPUT/apk"
APK="$OUTPUT/LBPPC-$ABI.apk"
BASE_APK="$BUILD/base-$ABI.apk"
ALIGNED_APK="$BUILD/aligned-$ABI.apk"
SDK=${ANDROID_HOME:-${ANDROID_SDK_ROOT:-}}
if [[ -z $SDK ]]; then SDK="$(cygpath -u "${LOCALAPPDATA:-C:/Users/pc/AppData/Local}")/Android/Sdk"; fi
BT="$SDK/build-tools/36.0.0"
AJAR_WIN=$(cygpath -m "$SDK/platforms/android-35/android.jar")
JBR="C:/Program Files/Android/Android Studio/jbr/bin"
PYTHON="C:/Python315/python.exe"
JAVA="$JBR/java.exe"
SDL_JAVA="$ROOT/android/src/sdl3/android-project/app/src/main/java"
[[ -f "$GPU/libmain.so" && -f "$PREFIX/lib/libSDL3.so" ]] || { echo "Build libmain.so and SDL3 first" >&2; exit 1; }
# Remove only this ABI's previous package so other ABI outputs remain intact.
echo "== removing old builds"
rm -f "$APK" "$APK".* "$BASE_APK" "$ALIGNED_APK" 2>/dev/null || true
mkdir -p "$BUILD/classes" "$BUILD/dex" "$BUILD/res/mipmap/hdpi"

cat > "$BUILD/AndroidManifest.xml" <<'EOF'
<?xml version="1.0" encoding="utf-8"?>
<manifest xmlns:android="http://schemas.android.com/apk/res/android"
          package="com.lbpmobile.lbp3" android:versionCode="1" android:versionName="1.0">
  <uses-sdk android:minSdkVersion="26" android:targetSdkVersion="35"/>
  <uses-permission android:name="android.permission.INTERNET"/>
  <uses-permission android:name="android.permission.ACCESS_NETWORK_STATE"/>
  <uses-permission android:name="android.permission.READ_EXTERNAL_STORAGE" android:maxSdkVersion="32"/>
  <uses-permission android:name="android.permission.WRITE_EXTERNAL_STORAGE" android:maxSdkVersion="32"/>
  <uses-permission android:name="android.permission.MANAGE_EXTERNAL_STORAGE"/>
  <application android:label="LBPMobile" android:icon="@drawable/ic_launcher" android:debuggable="true"
               android:extractNativeLibs="true" android:hardwareAccelerated="true">
    <activity android:name="org.libsdl.app.SDLActivity" android:exported="true" android:label="LBPMobile"
              android:screenOrientation="sensorLandscape"
              android:configChanges="layoutDirection|locale|orientation|uiMode|screenLayout|screenSize|smallestScreenSize|keyboard|keyboardHidden|navigation"
              android:launchMode="singleTask">
      <intent-filter>
        <action android:name="android.intent.action.MAIN"/>
        <category android:name="android.intent.category.LAUNCHER"/>
      </intent-filter>
    </activity>
    <activity android:name="com.lbppc.FolderPickerActivity" android:exported="false"
              android:theme="@android:style/Theme.Translucent.NoTitleBar"
              android:excludeFromRecents="true"
              android:configChanges="orientation|screenSize|keyboardHidden"/>
  </application>
</manifest>
EOF

echo "== copy icon"
mkdir -p "$BUILD/res/drawable"
cp "C:/Users/pc/Desktop/LBPMobile.png" "$BUILD/res/drawable/ic_launcher.png"
echo "== compile resources"
mkdir -p "$BUILD/res_compiled"
"$BT/aapt2.exe" compile --dir "$BUILD/res" -o "$BUILD/res_compiled/res.zip"
echo "== manifest and resource table"
"$BT/aapt2.exe" link -o "$BASE_APK" -I "$AJAR_WIN" --manifest "$BUILD/AndroidManifest.xml" \
    -R "$BUILD/res_compiled/res.zip" \
    --min-sdk-version 26 --target-sdk-version 35 --version-code 1 --version-name 1.0
if [ $? -ne 0 ]; then echo "aapt2 link FAILED"; exit 1; fi

echo "== SDLActivity classes"
mapfile -t sources < <(find "$SDL_JAVA" "$ROOT/android/java" -name '*.java' -print)
"$JBR/javac.exe" -source 17 -target 17 -nowarn -classpath "$AJAR_WIN" \
    -d "$BUILD/classes" "${sources[@]}"
find "$BUILD/classes" -name '*.class' -print0 | xargs -0 "$JAVA" -cp "$(cygpath -m "$BT/lib/d8.jar")" \
    com.android.tools.r8.D8 --min-api 26 --lib "$AJAR_WIN" --output "$BUILD/dex"

echo "== zip and sign"
$PYTHON "$ROOT/android/add_to_apk.py" "$BASE_APK" \
    "$BUILD/dex/classes.dex=classes.dex" \
    "$GPU/libmain.so=lib/$ABI/libmain.so" \
    "$PREFIX/lib/libSDL3.so=lib/$ABI/libSDL3.so"
"$BT/zipalign.exe" -f -p 4 "$BASE_APK" "$ALIGNED_APK"

KEYSTORE="$ROOT/android/debug.keystore"
if [[ ! -f $KEYSTORE ]]; then
    "$JBR/keytool.exe" -genkeypair -v -keystore "$KEYSTORE" -alias androiddebugkey \
        -storepass android -keypass android -dname "CN=Android Debug,O=Android,C=US" \
        -keyalg RSA -keysize 2048 -validity 10000
fi
"$JAVA" -cp "$(cygpath -m "$BT/lib/apksigner.jar")" com.android.apksigner.ApkSignerTool sign \
    --ks "$KEYSTORE" --ks-key-alias androiddebugkey --ks-pass pass:android \
    --key-pass pass:android --out "$APK" "$ALIGNED_APK"
"$JAVA" -cp "$(cygpath -m "$BT/lib/apksigner.jar")" com.android.apksigner.ApkSignerTool verify "$APK"
echo "== APK is fresh:"
ls -lh --time-style=full-iso "$APK"
test "$APK" -nt "$GPU/libmain.so" || { echo "ERROR: APK older than libmain.so - build did not refresh it" >&2; exit 1; }
