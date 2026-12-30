# iOS toolchain environment for this PC (run this before building iOS targets)
# Usage:  . C:\Users\pc\Desktop\LBPMobile-androidfiles\android\ios-toolchain-env.ps1

$env:THEOS = "C:\Users\pc\Desktop\ios-toolchain\theos"

$iosPaths = @(
  "C:\Program Files\LLVM\bin",                                            # clang / clang++ / ld64.lld / llvm-*
  "C:\Users\pc\Desktop\ios-toolchain",                                    # ldid.exe
  "$env:THEOS\bin",                                                       # theos scripts
  "C:\Users\pc\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.MCF.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin", # mingw32-make / ninja
  "C:\Users\pc\AppData\Local\Sideloadly",                                 # sideloader
  "C:\Users\pc\Desktop\ios-toolchain\altserver-install"                   # AltServer
)

foreach ($p in $iosPaths) {
  if ((Test-Path $p) -and ($env:PATH -notlike "*$p*")) { $env:PATH = "$p;$env:PATH" }
}

# sanity report
Write-Output "THEOS  = $env:THEOS"
foreach ($t in @("clang", "clang++", "ld64.lld", "lld", "llvm-ar", "ldid", "mingw32-make", "ninja")) {
  $c = Get-Command $t -ErrorAction SilentlyContinue
  if ($c) { Write-Output ("  {0,-14} -> {1}" -f $t, $c.Source) } else { Write-Output ("  {0,-14} -> MISSING" -f $t) }
}
$sdk = "$env:THEOS\sdks\iPhoneOS16.5.sdk"
if (Test-Path "$sdk\SDKSettings.plist") { Write-Output "  SDK            -> iPhoneOS16.5.sdk OK" } else { Write-Output "  SDK            -> iPhoneOS16.5.sdk MISSING" }
