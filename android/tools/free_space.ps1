$targets = @(
    'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\vulkan-loader-build\extract35',
    'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\vulkan-loader-build\extract36',
    'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\vulkan-loader-build\build',
    'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\vulkan-loader-build\Vulkan-Loader',
    'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\vulkan-loader-build\Vulkan-Headers',
    'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\vulkan-loader-build\headers-build',
    'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\vulkan-loader-build\headers-install',
    'C:\Users\pc\Desktop\LBPMobile-androidfiles\out\android\apk'
)
foreach ($t in $targets) {
    if (Test-Path $t) {
        Remove-Item -Recurse -Force $t -ErrorAction SilentlyContinue
        Write-Output ("removed " + $t)
    }
}
# old APK intermediates
Remove-Item 'C:\Users\pc\Desktop\LBPMobile-androidfiles\out\android\apk\base.apk','C:\Users\pc\Desktop\LBPMobile-androidfiles\out\android\apk\aligned.apk' -Force -ErrorAction SilentlyContinue
Write-Output ('free now: ' + [math]::Round((Get-PSDrive C).Free / 1GB, 2) + ' GB')
