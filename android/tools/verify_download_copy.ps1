param()
$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb.exe'
$sum = (& $adb -s emulator-5554 shell 'find /data/media/0/Download -type f -exec stat -c %s {} +' 2>$null)
$total = 0L
foreach ($l in $sum) { $t = "$l".Trim(); if ($t -match '^\d+$') { $total += [int64]$t } }
Write-Output ("device files bytes=" + $total)
$src = Get-ChildItem -LiteralPath 'D:\LittleBigPlanet 3 - [US] [EN] [1.28]' -Recurse -File -ErrorAction SilentlyContinue | Measure-Object -Property Length -Sum
Write-Output ("source bytes=" + $src.Sum + " files=" + $src.Count)
if ($total -eq $src.Sum) { Write-Output 'MATCH' } else { Write-Output 'MISMATCH' }
