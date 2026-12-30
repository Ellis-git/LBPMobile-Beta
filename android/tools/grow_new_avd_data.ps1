$cfg = 'C:\Users\pc\.android\avd\LBPPC_x86_64_16.avd\config.ini'
$lines = Get-Content $cfg
$found = $false
$lines = $lines | ForEach-Object {
    if ($_ -match '^disk\.dataPartition\.size') { $found = $true; 'disk.dataPartition.size = 64G' } else { $_ }
}
if (-not $found) { $lines += 'disk.dataPartition.size = 64G' }
$lines | Set-Content $cfg
Select-String -Path $cfg -Pattern 'disk.dataPartition|hw.ramSize' | ForEach-Object Line
