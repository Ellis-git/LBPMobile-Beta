param(
  [switch]$SkipGame,      # install the APK and the small files without the 13.48 GiB dump
  [switch]$Smoke          # use the --vulkan-only arguments
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$sdk = Join-Path $env:LOCALAPPDATA 'Android\Sdk'
$adb = Join-Path $sdk 'platform-tools\adb.exe'
$game = 'D:\LittleBigPlanet 3 - [US] [EN] [1.28]'
$prefix = '/data/local/tmp/lbppc'

& $adb shell "mkdir -p $prefix/out"
if (-not $SkipGame -and (Test-Path (Join-Path $game 'eboot.bin'))) {
  Write-Host "Pushing the game dump (13.48 GB, this takes a while)..."
  & $adb push $game "$prefix/game"
}
$prepared = Join-Path $root 'android\prepared\out'
foreach ($file in @('boot-linked.bin', 'content.bin')) {
  if (-not (Test-Path (Join-Path $prepared $file) -PathType Leaf)) {
    throw "Prepared Android file not found: $(Join-Path $prepared $file). Run android/prepare_android.py first."
  }
}
Write-Host 'Pushing the prepared Android game outputs...'
& $adb push ($prepared + [IO.Path]::DirectorySeparatorChar + '.') "$prefix/out"
$icon = Join-Path $root 'launcher\assets\logo-128.rgba'
if (Test-Path $icon) { & $adb push $icon "$prefix/logo-128.rgba" }

Write-Host 'Installing the APK...'
& $adb install -r (Join-Path $root 'out\android\LBPPC.apk')

Write-Host 'Installing arguments and environment...'
& $adb shell run-as com.lbpmobile.lbp3 mkdir -p files
& $adb push (Join-Path $root 'android\files\lbppc.args') "$prefix/lbppc.args"
& $adb push (Join-Path $root 'android\files\lbppc.env') "$prefix/lbppc.env"
& $adb shell "run-as com.lbpmobile.lbp3 cp $prefix/lbppc.args files/lbppc.args"
& $adb shell "run-as com.lbpmobile.lbp3 cp $prefix/lbppc.env files/lbppc.env"
& $adb shell "run-as com.lbpmobile.lbp3 mkdir -p files/user"

Write-Host 'Starting LBPPC...'
& $adb shell am force-stop com.lbpmobile.lbp3
& $adb shell am start -n com.lbpmobile.lbp3/org.libsdl.app.SDLActivity
Write-Host 'Following logcat (Ctrl+C to stop):'
& $adb logcat -s LBPPC:I SDL:I AndroidRuntime:E '*:F'
