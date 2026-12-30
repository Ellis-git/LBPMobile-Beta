param([switch]$SkipGame)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$adb = Join-Path $env:LOCALAPPDATA 'Android\Sdk\platform-tools\adb.exe'
$game = 'D:\LittleBigPlanet 3 - [US] [EN] [1.28]'
$prefix = '/data/local/tmp/lbppc'
& $adb shell "mkdir -p $prefix/out"
if (-not $SkipGame) {
  Write-Host "Pushing the game dump (13.48 GB)..."
  & $adb push $game "$prefix/game"
}
Write-Host 'Pushing the prepared outputs...'
& $adb push ((Join-Path $root 'out') + [IO.Path]::DirectorySeparatorChar + '.') "$prefix/out"
$icon = Join-Path $root 'launcher\assets\logo-128.rgba'
if (Test-Path $icon) { & $adb push $icon "$prefix/logo-128.rgba" }
Write-Host 'Pushing arguments and environment into the app...'
& $adb shell run-as com.lbpmobile.lbp3 mkdir -p files
& $adb push (Join-Path $root 'android\files\lbppc.args') "$prefix/lbppc.args"
& $adb push (Join-Path $root 'android\files\lbppc.env') "$prefix/lbppc.env"
& $adb shell "run-as com.lbpmobile.lbp3 cp $prefix/lbppc.args files/lbppc.args"
& $adb shell "run-as com.lbpmobile.lbp3 cp $prefix/lbppc.env files/lbppc.env"
& $adb shell "run-as com.lbpmobile.lbp3 mkdir -p files/user"
Write-Host 'Data pushed.'
