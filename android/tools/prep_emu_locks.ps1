# Clear stale emulator locks/crash reports for both AVDs (qemu is not running).
$avdRoot = "$env:USERPROFILE\.android\avd"
foreach ($name in @('LBPPC_x86_64', 'LBPPC_x86_64_16')) {
    $dir = Join-Path $avdRoot "$name.avd"
    if (-not (Test-Path $dir)) { continue }
    Get-ChildItem $dir -Filter '*.lock' -ErrorAction SilentlyContinue | ForEach-Object {
        Remove-Item $_.FullName -Force -ErrorAction SilentlyContinue
        Write-Output ("removed lock " + $_.Name + " (" + $name + ")")
    }
}
# move crash reports aside
$crashRoots = @("$env:USERPROFILE\.android", 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android', $env:TEMP)
foreach ($root in $crashRoots) {
    Get-ChildItem $root -Directory -Filter 'emu-crash-*' -ErrorAction SilentlyContinue | ForEach-Object {
        $reports = Get-ChildItem $_.FullName -Directory -Filter 'reports*' -ErrorAction SilentlyContinue
        foreach ($r in $reports) {
            $new = $r.FullName + '.old'
            if (Test-Path $new) { Remove-Item $new -Recurse -Force -ErrorAction SilentlyContinue }
            Rename-Item $r.FullName $new -ErrorAction SilentlyContinue
            Write-Output ("moved aside " + $r.FullName)
        }
    }
}
Write-Output 'LOCKS_CLEARED'
