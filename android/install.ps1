param([switch]$SkipData)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$sdk = Join-Path $env:LOCALAPPDATA 'Android\Sdk'
$adb = Join-Path $sdk 'platform-tools\adb.exe'
$apk = Join-Path $root 'out\android\LBPPC.apk'
if (-not (Test-Path $apk)) { throw "No APK: $apk (run android/make-apk.sh first)" }
& $adb wait-for-device
if (-not $SkipData) {
  & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'push-data.ps1') -SkipGame
}
Write-Host 'Installing LBPPC.apk...'
& $adb install -r $apk
Write-Host 'Starting LBPPC...'
& $adb shell am force-stop com.lbpmobile.lbp3
& $adb shell am start -n com.lbpmobile.lbp3/org.libsdl.app.SDLActivity
Write-Host 'Logcat (Ctrl+C to stop):'
& $adb logcat -s LBPPC:I SDL:I AndroidRuntime:E '*:F'
