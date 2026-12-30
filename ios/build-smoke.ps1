$ErrorActionPreference = "Stop"
$root  = "C:\Users\pc\Desktop\LBPPC-main\ios"
$cmake = "C:\Program Files\CMake\bin\cmake.exe"
$ninja = Get-Command ninja -ErrorAction SilentlyContinue
if (-not $ninja) { Write-Output "ninja not on PATH"; exit 1 }
$build = "$root\smoke\build"

if (Test-Path $build) { Remove-Item $build -Recurse -Force }

Write-Output "=== configure ==="
& $cmake -S "$root\smoke" -B $build -G Ninja `
    -DCMAKE_TOOLCHAIN_FILE="$root\toolchain\ios-arm64.cmake" `
    -DCMAKE_BUILD_TYPE=Release 2>&1 | ForEach-Object { Write-Output "  $_" }
if ($LASTEXITCODE -ne 0) { Write-Output "CONFIGURE FAILED ($LASTEXITCODE)"; exit 1 }

Write-Output "=== build ==="
& $cmake --build $build 2>&1 | ForEach-Object { Write-Output "  $_" }
if ($LASTEXITCODE -ne 0) { Write-Output "BUILD FAILED ($LASTEXITCODE)"; exit 1 }

Write-Output "=== Mach-O verification of every produced binary ==="
$llvmObjDump = "C:\Program Files\LLVM\bin\llvm-objdump.exe"
$found = @{}
Get-ChildItem $build -Recurse -File -ErrorAction SilentlyContinue | ForEach-Object {
  $found[(Split-Path $_.Name -Leaf)] = $_
}
$targets = @("smoke_c","smoke_c_link","smoke_cpp_exe","libsmoke_dylib.dylib")
foreach ($n in $targets) {
  $f = $found[$n]
  if (-not $f) { Write-Output ("  {0,-24} NOT FOUND" -f $n); continue }
  $b = [System.IO.File]::ReadAllBytes($f.FullName)
  $hex = ($b[0..3] | ForEach-Object { $_.ToString("X2") }) -join ""
  $magic = "0x" + $hex
  $cputype = [BitConverter]::ToUInt32($b, 4)
  $isMachO = ($hex -eq "CFFAEDFE")
  $arch = if ($cputype -eq 16777228) { "arm64" } else { "0x{0:X}" -f $cputype }
  Write-Output ("  {0,-24} {1,9:N0} B  magic={2}  cpu={3}  MachO={4}" -f $n, $b.Length, $magic, $arch, $isMachO)
  # This llvm-objdump's auto-detected Mach-O path prints the requested info and
  # then fails on stderr with "Invalid/Unsupported object file format" (exit 1);
  # combined with $ErrorActionPreference='Stop' and 2>&1 that aborts the script.
  # Explicit --macho mode is clean (exit 0) and prints the same headers.
  $eap = $ErrorActionPreference
  $ErrorActionPreference = 'Continue'
  $od = & $llvmObjDump --macho --private-headers $f.FullName 2>&1 | Select-Object -First 6
  $ErrorActionPreference = $eap
  $od | ForEach-Object { Write-Output ("      " + $_) }
}
Write-Output "=== SMOKE DONE ==="
