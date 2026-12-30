$ws = New-Object -ComObject WScript.Shell
$q = Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Sort-Object StartTime -Descending
# find the emulator window for the Android 16 AVD via its adb serial's qemu args is hard;
# just activate each emulator window title containing the AVD name
Add-Type -AssemblyName System.Windows.Forms
Get-Process | Where-Object { $_.MainWindowTitle -match '16|Android' } | ForEach-Object {
    Write-Output ("window: " + $_.Id + " " + $_.MainWindowTitle)
    $ws.AppActivate($_.Id) | Out-Null
}
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | ForEach-Object {
    Write-Output ("qemu: " + $_.Id + " title='" + $_.MainWindowTitle + "'")
}
