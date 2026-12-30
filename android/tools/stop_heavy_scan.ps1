# Stop any heavy forensic scan processes immediately
$targets = Get-CimInstance Win32_Process -Filter "Name='powershell.exe'" | Where-Object { $_.CommandLine -match 'forensics2' }
foreach ($p in $targets) {
    Write-Output ("stopping scan pid=" + $p.ProcessId)
    Stop-Process -Id $p.ProcessId -Force -ErrorAction SilentlyContinue
}
Write-Output 'SCAN_STOPPED'
