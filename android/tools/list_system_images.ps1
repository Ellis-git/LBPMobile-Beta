$sdk = 'C:\Users\pc\AppData\Local\Android\Sdk'
$sm = Get-ChildItem "$sdk\cmdline-tools" -Recurse -Filter 'sdkmanager.bat' -ErrorAction SilentlyContinue | Select-Object -First 1
Write-Output ("sdkmanager: " + ($sm | ForEach-Object { $_.FullName }))
$java = 'C:\Program Files\Android\Android Studio\jbr\bin\java.exe'
Write-Output ("java: " + (Test-Path $java))
if ($sm) {
    $env:JAVA_HOME = 'C:\Program Files\Android\Android Studio\jbr'
    & $sm.FullName --list 2>&1 | Select-String -Pattern 'system-images;android-3[0-9];google_apis;x86_64|system-images;android-4[0-9]' | Select-Object -First 30
}
