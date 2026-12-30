$ErrorActionPreference = "Continue"
$dest = "C:\Users\pc\Desktop\ios-toolchain"
Add-Type -AssemblyName System.IO.Compression.FileSystem

# --- 1. Theos core ---
$theosRoot = "$dest\theos"
if (-not (Test-Path "$theosRoot\makefiles")) {
  Write-Output "Extracting theos-master.zip ..."
  $tmp = "$dest\_theos_tmp"
  if (Test-Path $tmp) { Remove-Item $tmp -Recurse -Force }
  [System.IO.Compression.ZipFile]::ExtractToDirectory("$dest\theos-master.zip", $tmp)
  $inner = Get-ChildItem $tmp -Directory | Select-Object -First 1
  Move-Item $inner.FullName $theosRoot
  Remove-Item $tmp -Recurse -Force
  Write-Output "  -> $theosRoot"
} else { Write-Output "theos already extracted" }

# --- 2. SDKs into $THEOS/sdks ---
$sdksDest = "$theosRoot\sdks"
New-Item -ItemType Directory -Force -Path $sdksDest | Out-Null
if (-not (Test-Path "$sdksDest\iPhoneOS16.5.sdk")) {
  Write-Output "Extracting sdks-master.zip (72939 entries, may take a minute) ..."
  $tmp2 = "$dest\_sdks_tmp"
  if (Test-Path $tmp2) { Remove-Item $tmp2 -Recurse -Force }
  [System.IO.Compression.ZipFile]::ExtractToDirectory("$dest\sdks-master.zip", $tmp2)
  $inner2 = Get-ChildItem $tmp2 -Directory | Select-Object -First 1
  Get-ChildItem $inner2.FullName -Directory | ForEach-Object {
    $t = Join-Path $sdksDest $_.Name
    if (-not (Test-Path $t)) { Move-Item $_.FullName $t }
  }
  Remove-Item $tmp2 -Recurse -Force
} else { Write-Output "sdks already extracted" }

# --- 3. AltServer ---
$altDest = "$dest\altserver"
if (-not (Test-Path "$altDest\AltServer.exe")) {
  Write-Output "Extracting altinstaller.zip ..."
  [System.IO.Compression.ZipFile]::ExtractToDirectory("$dest\altinstaller.zip", $altDest)
} else { Write-Output "altserver already extracted" }

Write-Output ""
Write-Output "=== VERIFY: Theos layout ==="
foreach ($p in @("makefiles","bin","lib","vendor","sdks","toolchain")) {
  $f = Join-Path $theosRoot $p
  if (Test-Path $f) { Write-Output ("  OK   {0}" -f $p) } else { Write-Output ("  MISS {0}" -f $p) }
}
Write-Output "=== VERIFY: installed SDKs ==="
Get-ChildItem $sdksDest -Directory -ErrorAction SilentlyContinue | ForEach-Object {
  $sysroot = Join-Path $_.FullName "SDKSettings.plist"
  $hasSys = if (Test-Path $sysroot) { "sysroot-OK" } else { "no-SDKSettings" }
  $usr = Join-Path $_.FullName "usr\lib"
  $n = if (Test-Path $usr) { (Get-ChildItem $usr -File -ErrorAction SilentlyContinue).Count } else { 0 }
  Write-Output ("  {0,-22} {1,-14} usr/lib files={2}" -f $_.Name, $hasSys, $n)
}
Write-Output "=== VERIFY: AltServer ==="
Get-ChildItem $altDest -Recurse -File -ErrorAction SilentlyContinue | Select-Object -First 10 Name, @{n='MB';e={[math]::Round($_.Length/1MB,2)}} | Format-Table -AutoSize
Write-Output "=== VERIFY: Sideloadly exe ==="
Write-Output ("  {0:N1} MB  {1}" -f ((Get-Item "$dest\SideloadlySetup64.exe").Length/1MB), (Get-Item "$dest\SideloadlySetup64.exe").VersionInfo.FileVersion)
