$stage = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\move-staging'
$dst = "$stage\LBP3"
$src = "$stage\LBP3\LBP3"
if (Test-Path $src) {
    Write-Output 'merging nested LBP3/LBP3 up into LBP3 ...'
    $r = robocopy $src $dst /E /MOVE /R:1 /W:1 /NFL /NDL /NP
    $r | Select-Object -Last 8
    if ($LASTEXITCODE -ge 8) { Write-Output "ROBOCOPY_FAILED code=$LASTEXITCODE" } else { Write-Output 'MERGE_OK' }
} else {
    Write-Output 'no nesting, structure already clean'
}
# host file list (size + relative path)
$list = Get-ChildItem $dst -Recurse -File | ForEach-Object {
    $rel = $_.FullName.Substring($dst.Length + 1) -replace '\\', '/'
    "$($_.Length)  ./$rel"
} | Sort-Object
$list | Set-Content "$stage\host_list.txt"
$bytes = ($list | ForEach-Object { [int64]($_ -split '  ')[0] } | Measure-Object -Sum).Sum
Write-Output ("host files=" + $list.Count + "  bytes=" + $bytes + "  GB=" + [math]::Round($bytes / 1GB, 2))
