$root = 'C:\Users\pc\Desktop\LBPMobile-androidfiles'
Write-Output '--- biggest workspace items before ---'
Get-ChildItem $root -Directory | ForEach-Object {
    $size = (Get-ChildItem $_.FullName -Recurse -File -ErrorAction SilentlyContinue | Measure-Object Length -Sum).Sum
    [PSCustomObject]@{ Dir = $_.Name; GB = [math]::Round($size / 1GB, 2) }
} | Sort-Object GB -Descending | Format-Table -AutoSize
Write-Output ('free before: ' + [math]::Round((Get-PSDrive C).Free / 1GB, 2) + ' GB')
