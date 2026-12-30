param()
$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb.exe'
$serial = 'emulator-5554'
$sourceRoot = 'D:\LittleBigPlanet 3 - [US] [EN] [1.28]'
$remoteRoot = '/data/media/0/Download'
$missingFile = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\missing_list.txt'
$log = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\push_missing_lbp3.log'
function Say($m) { $m | Out-File -Append $log; Write-Output $m }

Say '=== PUSHING MISSING LBP3 FILES ==='
$relList = Get-Content $missingFile
$parentDirs = @{}
foreach ($rel in $relList) {
    $rel = $rel.Trim()
    $parent = Split-Path $rel -Parent
    if ($parent -and -not $parentDirs.ContainsKey($parent)) { $parentDirs[$parent] = $true }
}
foreach ($parent in ($parentDirs.Keys | Sort-Object)) {
    $remoteDir = if ($parent -eq '.') { $remoteRoot } else { $remoteRoot + '/' + $parent }
    Say ("mkdir -p " + $remoteDir)
    & $adb -s $serial shell "mkdir -p $remoteDir" 2>&1 | ForEach-Object { Say $_ }
}
$i = 0
foreach ($rel in $relList) {
    $rel = $rel.Trim()
    $local = Join-Path $sourceRoot ($rel -replace '/', '\')
    $remote = $remoteRoot + '/' + $rel
    $i++
    Say ("push $i/$($relList.Count): " + $rel)
    $out = & $adb -s $serial push $local $remote 2>&1
    $out | ForEach-Object { Say $_ }
}
Say ("=== PUSHED " + $i + " ===")
