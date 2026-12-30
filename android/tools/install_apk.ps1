param([string]$Apk)
$ok = $false
for ($i = 1; $i -le 4 -and -not $ok; $i++) {
  $out = & "C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb" -s emulator-5554 install -r --no-incremental -g $Apk 2>&1 | Select-Object -Last 1
  Write-Output ("try " + $i + ": " + $out)
  if ($out -match 'Success') { $ok = $true } else { Start-Sleep -Seconds 5 }
}
Write-Output ("install_ok=" + $ok)
if ($ok) { exit 0 } else { exit 1 }
