Get-ChildItem 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\prefix\include\vulkan' -Filter '*.hpp' | ForEach-Object {
    $m = Select-String -Path $_.FullName -Pattern 'getToolProperties' -List
    if ($m) { Write-Output $_.Name }
}
