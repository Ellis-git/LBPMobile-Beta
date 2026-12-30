$ErrorActionPreference = "Continue"
$dest = "C:\Users\pc\Desktop\ios-toolchain"
Add-Type -AssemblyName System.IO.Compression.FileSystem

Write-Output "=== ZIP integrity ==="
foreach ($z in @("$dest\theos-master.zip", "$dest\sdks-master.zip", "$dest\altinstaller.zip")) {
  if (-not (Test-Path $z)) { Write-Output "MISSING $z"; continue }
  try {
    $a = [System.IO.Compression.ZipFile]::OpenRead($z)
    $n = $a.Entries.Count
    $bad = 0
    foreach ($e in $a.Entries) { try { $s = $e.Open(); $s.Dispose() } catch { $bad++ } }
    $a.Dispose()
    Write-Output ("OK   {0}  entries={1} bad={2}  {3:N1} MB" -f (Split-Path $z -Leaf), $n, $bad, ((Get-Item $z).Length/1MB))
  } catch { Write-Output ("FAIL {0}  {1}" -f (Split-Path $z -Leaf), $_.Exception.Message) }
}

Write-Output "=== EXE sanity (PE header) ==="
$exe = "$dest\SideloadlySetup64.exe"
$fs = [System.IO.File]::OpenRead($exe)
$br = New-Object System.IO.BinaryReader($fs)
$fs.Position = 0
$mz = $br.ReadBytes(2)
$fs.Position = 0x3C
$peOff = $br.ReadInt32()
$fs.Position = $peOff
$pe = $br.ReadBytes(4)
$br.Close(); $fs.Close()
$magic = [System.Text.Encoding]::ASCII.GetString($pe)
$size = (Get-Item $exe).Length
Write-Output ("MZ={0} PEsig={1} offset=0x{2:X} size={3:N1} MB" -f [System.Text.Encoding]::ASCII.GetString($mz), $magic, $peOff, ($size/1MB))
if ([System.Text.Encoding]::ASCII.GetString($mz) -eq "MZ" -and $magic -eq "PE`0`0") { Write-Output "-> valid PE executable" } else { Write-Output "-> INVALID / not an exe" }
