param()
$java = 'C:\Program Files\Android\Android Studio\jbr\bin\java.exe'
$d8jar = 'C:\Users\pc\AppData\Local\Android\Sdk\build-tools\36.0.0\lib\d8.jar'
$androidjar = 'C:\Users\pc\AppData\Local\Android\Sdk\platforms\android-35\android.jar'
$classes = Get-ChildItem 'C:\Users\pc\Desktop\LBPMobile-androidfiles\out\android\apk\classes' -Recurse -Filter '*.class' | ForEach-Object { $_.FullName }
$output = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\out\android\apk\dex'
& $java -cp $d8jar com.android.tools.r8.D8 --min-api 26 --lib $androidjar --output $output @classes
