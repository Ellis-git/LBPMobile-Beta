# Proof that the LBP3 folder (and game dump) really moved to the Android 16 AVD:
# compares file count + total bytes old-vs-new and hashes a few big files on both sides.
$adb = 'C:\Users\pc\AppData\Local\Android\Sdk\platform-tools\adb'
Write-Output '=== 1. SOURCE (old AVD, emulator-5554) ==='
& $adb -s emulator-5554 shell 'du -sb /data/media/0/LBP3; find /data/media/0/LBP3 -type f | wc -l; du -sb /data/local/tmp/lbppc; find /data/local/tmp/lbppc -type f | wc -l'
Write-Output '=== 2. DESTINATION (Android 16 AVD, emulator-5556) ==='
& $adb -s emulator-5556 shell 'du -sb /storage/emulated/0/LBP3; find /storage/emulated/0/LBP3 -type f | wc -l; du -sb /data/local/tmp/lbppc; find /data/local/tmp/lbppc -type f | wc -l'
Write-Output '=== 3. sha256: big LBP3 files (source vs destination) ==='
foreach ($f in @('base_001.farc', 'chunk1_001.farc', 'craftworld_001.farc')) {
    $a = (& $adb -s emulator-5554 shell "sha256sum /data/media/0/LBP3/$f" 2>$null) -join ' '
    $b = (& $adb -s emulator-5556 shell "sha256sum /storage/emulated/0/LBP3/$f" 2>$null) -join ' '
    $ha = if ($a -match '^([0-9a-f]+)') { $Matches[1] } else { 'MISSING' }
    $hb = if ($b -match '^([0-9a-f]+)') { $Matches[1] } else { 'MISSING' }
    $verdict = if ($ha -eq $hb -and $ha -ne 'MISSING') { 'MATCH' } else { 'DIFF' }
    Write-Output ("$f : " + $verdict)
    Write-Output ("   src=" + $ha)
    Write-Output ("   dst=" + $hb)
}
Write-Output '=== 4. sha256: game eboot (source vs destination) ==='
$ea = (& $adb -s emulator-5554 shell 'sha256sum /data/local/tmp/lbppc/game/*.elf 2>$dev/null; find /data/local/tmp/lbppc -name "eboot*" -o -name "*.elf" | head -3' 2>$null) -join "`n"
Write-Output ("src candidates: " + $ea)
$eb = (& $adb -s emulator-5556 shell 'find /data/local/tmp/lbppc -name "eboot*" -o -name "*.elf" | head -3' 2>$null) -join "`n"
Write-Output ("dst candidates: " + $eb)
Write-Output '=== PROOF_DONE ==='
