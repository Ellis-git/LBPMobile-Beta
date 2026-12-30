$sdk = 'C:\Users\pc\AppData\Local\Android\Sdk'
$sm = "$sdk\cmdline-tools\latest\bin\sdkmanager.bat"
$env:JAVA_HOME = 'C:\Program Files\Android\Android Studio\jbr'
Write-Output 'accepting licenses and downloading system-images;android-36;google_apis;x86_64 ...'
$answers = ("y`n" * 20)
$answers | & $sm --sdk_root=$sdk "system-images;android-36;google_apis;x86_64" 2>&1 | Select-Object -Last 10
Write-Output '--- installed ---'
Get-ChildItem "$sdk\system-images\android-36\google_apis\x86_64" -ErrorAction SilentlyContinue | Select-Object Name, Length | Format-Table -AutoSize
