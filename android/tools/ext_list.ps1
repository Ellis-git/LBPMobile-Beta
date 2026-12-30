$log = 'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\game-current.log'
$names = Select-String -Path $log -Pattern 'Extension (\S+) unavailable' | ForEach-Object { $_.Matches[0].Groups[1].Value }
$names = $names | Sort-Object -Unique
Write-Output ('UNAVAILABLE (' + $names.Count + '):')
$names
