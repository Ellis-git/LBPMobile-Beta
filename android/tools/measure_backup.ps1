$p = 'C:\Users\pc\Desktop\Backup LBP3\LBP3'
$files = [System.IO.Directory]::EnumerateFiles($p, '*', [System.IO.SearchOption]::AllDirectories)
$n = 0; $bytes = 0
foreach ($f in $files) { $n++; $fi = [System.IO.FileInfo]::new($f); $bytes += $fi.Length }
Write-Output ("Backup LBP3/LBP3: files=" + $n + "  GB=" + [math]::Round($bytes/1GB,2))
$sub = Get-ChildItem $p -Directory | Select-Object -First 10 -ExpandProperty Name
Write-Output ("subdirs: " + ($sub -join ', '))
