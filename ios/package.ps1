# Assemble ios-build/LBPPC.app into an installable .ipa (Payload/ layout).
#
#   powershell -File package.ps1               # -> ios-build\LBPPC.ipa
#   powershell -File package.ps1 -Out C:\x.ipa
#
# Entry names are written with forward slashes by hand: iOS's installer rejects
# '\' separators, which is exactly what Compress-Archive produces on Windows.
param([string]$Out = "")
$ErrorActionPreference = "Stop"
$ROOT = Split-Path -Parent $PSScriptRoot
$APP  = Join-Path $ROOT "ios-build\LBPPC.app"
if (-not (Test-Path "$APP\LBPPC"))     { throw "ios-build\LBPPC.app is not built yet - run build-game.ps1 first" }
if (-not (Test-Path "$APP\Info.plist")) { throw "Info.plist missing from LBPPC.app" }
if (-not $Out) { $Out = Join-Path $ROOT "ios-build\LBPPC.ipa" }
if (Test-Path $Out) { Remove-Item -Force $Out }

Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$stage = Join-Path ([System.IO.Path]::GetTempPath()) ([guid]::NewGuid().ToString("N"))
try {
    $payload = Join-Path $stage "Payload"
    New-Item -ItemType Directory -Force -Path $payload | Out-Null
    Copy-Item -Recurse $APP (Join-Path $payload "LBPPC.app")

    $zip = [System.IO.Compression.ZipFile]::Open($Out, 'Create')
    try {
        $base = $stage.Length + 1
        Get-ChildItem -Recurse $stage | ForEach-Object {
            $rel = $_.FullName.Substring($base) -replace '\\', '/'
            if ($_.PSIsContainer) {
                [void]$zip.CreateEntry($rel + '/')
            } else {
                [void][System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $_.FullName, $rel)
            }
        }
    } finally { $zip.Dispose() }
} finally {
    if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
}
$mb = [math]::Round((Get-Item $Out).Length / 1MB, 1)
Write-Output "built $Out ($mb MB)"
Write-Output "unsigned: Sideloadly/AltStore re-sign it on install; App Store/TestFlight needs codesign on macOS."
