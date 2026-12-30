$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
$stage = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\move-staging'
$dst = "$stage\LBP3"

Write-Output '--- generate source file list on old AVD ---'
& $adb -s emulator-5554 root | Out-Null
Start-Sleep -Seconds 3
& $adb -s emulator-5554 wait-for-device
$raw = & $adb -s emulator-5554 shell "cd /data/media/0/LBP3 && find . -type f -exec stat -c '%s %n' {} \;"
$src = @{}
foreach ($line in $raw) {
    $t = "$line".TrimEnd("`r")
    if ($t -match '^\s*(\d+)\s+(\..+)$') {
        $src[$Matches[2]] = [int64]$Matches[1]
    }
}
Write-Output ('source files=' + $src.Count)

# host files
$hmap = @{}
foreach ($line in (Get-Content "$stage\host_list.txt")) {
    if ($line -match '^(\d+)\s+(\./.+)$') {
        $hmap[$Matches[2]] = [int64]$Matches[1]
    }
}
Write-Output ('host files=' + $hmap.Count)

$missing = @()
foreach ($k in $src.Keys) {
    if (-not $hmap.ContainsKey($k) -or $hmap[$k] -ne $src[$k]) { $missing += $k }
}
$missing = $missing | Sort-Object
Write-Output ('missing_or_partial=' + $missing.Count)

if ($missing.Count -eq 0) { Write-Output 'PULL_NOT_NEEDED'; exit 0 }

$missing | Set-Content "$stage\missing_list.txt"
Write-Output '--- pulling missing files ---'
$i = 0
$failed = 0
foreach ($rel in $missing) {
    $i++
    $remote = '/data/media/0/LBP3/' + $rel.Substring(2)
    $local = Join-Path $dst ($rel.Substring(2) -replace '/', '\')
    $dir = Split-Path $local -Parent
    New-Item -ItemType Directory -Force -Path $dir | Out-Null
    $out = & $adb -s emulator-5554 pull $remote $local 2>&1 | Select-Object -Last 1
    if ("$out" -match 'pulled') {
        if ($i % 25 -eq 0) { Write-Output ("  progress " + $i + "/" + $missing.Count) }
    } else {
        $failed++
        Write-Output ("FAIL " + $rel + " :: " + $out)
    }
}
Write-Output ("PULL_DONE pulled=" + ($missing.Count - $failed) + " failed=" + $failed)
