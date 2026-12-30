$sdk = 'C:\Users\pc\AppData\Local\Android\Sdk'
$env:JAVA_HOME = 'C:\Program Files\Android\Android Studio\jbr'
$avm = "$sdk\cmdline-tools\latest\bin\avdmanager.bat"
$name = 'LBPPC_x86_64_16'
$existing = & $avm list avd 2>&1 | Out-String
if ($existing -match [regex]::Escape($name)) {
    Write-Output "AVD $name already exists"
} else {
    'no' | & $avm create avd -n $name -k "system-images;android-36;google_apis;x86_64" -d pixel_6 --force 2>&1 | Select-Object -Last 3
}
$cfg = "$env:USERPROFILE\.android\avd\$name.avd\config.ini"
if (Test-Path $cfg) {
    $lines = Get-Content $cfg
    $lines = $lines | ForEach-Object {
        if ($_ -match '^hw\.ramSize') { 'hw.ramSize = 4096' } else { $_ }
    }
    if (-not ($lines -match '^hw\.ramSize')) { $lines += 'hw.ramSize = 4096' }
    $lines | Set-Content $cfg
    Write-Output "config updated: $cfg"
    Select-String -Path $cfg -Pattern 'hw.ramSize|image.sysdir|target|hw.gpu' | ForEach-Object { $_.Line }
}
