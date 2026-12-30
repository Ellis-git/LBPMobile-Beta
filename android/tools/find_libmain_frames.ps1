$path = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\threaddump.txt'
$raw = [System.IO.File]::ReadAllText($path)
$txt = $raw -replace [string][char]0, ''
$lines = $txt -split "`n" | ForEach-Object { $_.TrimEnd("`r") }
$thread = ''
for ($i = 0; $i -lt $lines.Count; $i++) {
    if ($lines[$i] -match '^"(.+)" sysTid=(\d+)') { $thread = $matches[1] + ' tid=' + $matches[2] }
    if ($lines[$i] -match 'libmain') { Write-Output ($thread + ' :: ' + $lines[$i].Trim()) }
}
