p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\make-apk.sh'
s = open(p, encoding='utf-8').read()
old = """echo "== copy icon"
copy "C:/Users/pc/Desktop/LBPMobile.png" "$BUILD/res/mipmap/ic_launcher.png"
echo "== manifest and resource table"
"$BT/aapt2.exe" link -o "$BUILD/base.apk" -I "$AJAR_WIN" --manifest "$BUILD/AndroidManifest.xml" \\
    --min-sdk-version 26 --target-sdk-version 35 --version-code 1 --version-name 1.0
if [ $? -ne 0 ]; then echo "aapt2 link FAILED"; exit 1; fi"""
new = """echo "== copy icon"
mkdir -p "$BUILD/res/drawable"
cp "C:/Users/pc/Desktop/LBPMobile.png" "$BUILD/res/drawable/ic_launcher.png"
echo "== compile resources"
mkdir -p "$BUILD/res_compiled"
"$BT/aapt2.exe" compile --dir "$BUILD/res" -o "$BUILD/res_compiled/res.zip"
echo "== manifest and resource table"
"$BT/aapt2.exe" link -o "$BUILD/base.apk" -I "$AJAR_WIN" --manifest "$BUILD/AndroidManifest.xml" \\
    -R "$BUILD/res_compiled/res.zip" \\
    --min-sdk-version 26 --target-sdk-version 35 --version-code 1 --version-name 1.0
if [ $? -ne 0 ]; then echo "aapt2 link FAILED"; exit 1; fi"""
if old not in s:
    print('NOT FOUND')
    raise SystemExit(1)
open(p, 'w', encoding='utf-8', newline='\n').write(s.replace(old, new))
print('ok')
