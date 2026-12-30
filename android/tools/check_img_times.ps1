$avd = "$env:USERPROFILE\.android\avd\LBPPC_x86_64.avd"
Get-Item "$avd\userdata-qemu.img", "$avd\userdata-qemu.img.qcow2", "$avd\encryptionkey.img.qcow2", "$avd\AVD.conf", "$avd\initrd" -ErrorAction SilentlyContinue | Select-Object Name, @{n='MB';e={[math]::Round($_.Length/1MB,2)}}, LastWriteTime | Format-Table -AutoSize
Write-Output ("now=" + (Get-Date))
