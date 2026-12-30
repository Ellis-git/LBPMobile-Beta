$ErrorActionPreference = "Continue"
$dest = "C:\Users\pc\Desktop\ios-toolchain"
New-Item -ItemType Directory -Force -Path $dest | Out-Null
New-Item -ItemType Directory -Force -Path "$dest\tools" | Out-Null

Add-Type -AssemblyName System.Net.Http
$hc = New-Object System.Net.Http.HttpClient
$hc.Timeout = [TimeSpan]::FromSeconds(600)
$hc.DefaultRequestHeaders.UserAgent.ParseAdd("Mozilla/5.0 (Windows NT 10.0; Win64; x64)")

function Get-File($url, $out) {
  if (Test-Path $out) {
    $sz = (Get-Item $out).Length
    if ($sz -gt 1024) { Write-Output ("SKIP (exists {0:N1} MB) {1}" -f ($sz/1MB), (Split-Path $out -Leaf)); return $true }
  }
  Write-Output ("GET {0}" -f $url)
  try {
    $msg = New-Object System.Net.Http.HttpRequestMessage([System.Net.Http.HttpMethod]::Get, $url)
    $r = $hc.SendAsync($msg, [System.Net.Http.HttpCompletionOption]::ResponseHeadersRead).Result
    if (-not $r.IsSuccessStatusCode) { Write-Output ("  FAIL status={0}" -f [int]$r.StatusCode); return $false }
    $len = if ($r.Content.Headers.ContentLength) { $r.Content.Headers.ContentLength } else { 0 }
    $fs = [System.IO.File]::Create($out)
    $stream = $r.Content.ReadAsStreamAsync().Result
    $stream.CopyTo($fs)
    $fs.Close(); $stream.Close(); $r.Dispose(); $msg.Dispose()
    $sz = (Get-Item $out).Length
    Write-Output ("  OK {0:N1} MB (expected {1:N1} MB) -> {2}" -f ($sz/1MB), ($len/1MB), (Split-Path $out -Leaf))
    if ($len -gt 0 -and $sz -lt $len) { Write-Output "  WARNING: truncated"; return $false }
    return $true
  } catch { Write-Output ("  ERROR: {0}" -f $_.Exception.Message); return $false }
}

$jobs = @(
  @{ u = "https://codeload.github.com/theos/theos/zip/refs/heads/master"; o = "$dest\theos-master.zip" },
  @{ u = "https://codeload.github.com/theos/sdks/zip/refs/heads/master";  o = "$dest\sdks-master.zip" },
  @{ u = "https://sideloadly.io/SideloadlySetup64.exe";                  o = "$dest\SideloadlySetup64.exe" },
  @{ u = "https://cdn.altstore.io/file/altstore/altinstaller.zip";       o = "$dest\altinstaller.zip" }
)
foreach ($j in $jobs) { Get-File $j.u $j.o | Out-Null }

Write-Output "=== RESULT ==="
Get-ChildItem $dest -File | Select-Object Name, @{n='MB';e={[math]::Round($_.Length/1MB,2)}}, LastWriteTime | Format-Table -AutoSize
