$a = Get-Content 'C:\Users\pc\AppData\Local\Android\Sdk\system-images\android-31\google_apis\x86_64\advancedFeatures.ini' -ErrorAction SilentlyContinue
$b = Get-Content 'C:\Users\pc\AppData\Local\Android\Sdk\system-images\android-35\google_apis\x86_64\advancedFeatures.ini' -ErrorAction SilentlyContinue
Write-Output '--- API31 ---'
$a
Write-Output '--- API35 ---'
$b
