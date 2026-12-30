param()
$source = 'D:\LittleBigPlanet 3 - [US] [EN] [1.28]'
$destParent = 'C:\Users\pc\Downloads'
$dest = Join-Path $destParent 'LittleBigPlanet 3 - [US] [EN] [1.28]'
if (Test-Path $dest) { Write-Output ('DEST_EXISTS ' + $dest); exit 1 }
Move-Item -LiteralPath $source -Destination $dest -Force -Recurse
Write-Output ('MOVED ' + $source + ' -> ' + $dest)
