param([string]$Path)
$fs = [System.IO.File]::OpenRead($Path)
$b = New-Object byte[] 8
$fs.Read($b, 0, 8) | Out-Null
$fs.Close()
($b | ForEach-Object { $_.ToString('x2') }) -join ' '
