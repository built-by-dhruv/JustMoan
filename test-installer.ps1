# Intended for a clean, disposable Windows runner.
$ErrorActionPreference = 'Stop'
if ($env:RUNNER_ENVIRONMENT -ne 'github-hosted') { throw 'Use a clean hosted Windows runner' }
$app = Join-Path $env:LOCALAPPDATA 'Programs\JustMoan'
$desktop = Join-Path ([Environment]::GetFolderPath('DesktopDirectory')) 'JustMoan.lnk'
$start = Join-Path ([Environment]::GetFolderPath('Programs')) 'JustMoan.lnk'
$exe = Join-Path $app 'JustMoan.exe'
if ((Test-Path $app) -or (Test-Path $desktop) -or (Test-Path $start)) { throw 'Existing installation found' }
$flags = '/VERYSILENT /NORESTART /SUPPRESSMSGBOXES'
$setup = Start-Process -FilePath .\dist\JustMoan-Setup.exe -ArgumentList $flags -WindowStyle Hidden -Wait -PassThru
if ($setup.ExitCode) { throw "Installation failed $($setup.ExitCode)" }
$shell = New-Object -ComObject WScript.Shell
foreach ($link in @($desktop,$start)) {
    if (!(Test-Path $link) -or $shell.CreateShortcut($link).TargetPath -ne $exe) {throw "Invalid shortcut $link"}
}
foreach ($file in (Get-ChildItem bin -Recurse -File -Include *.bin,JustMoan.exe,*-LICENSE.txt)) {
    $installed = Join-Path $app ([IO.Path]::GetRelativePath((Resolve-Path bin).Path,$file.FullName))
    if ((Get-FileHash $file.FullName).Hash -ne (Get-FileHash $installed).Hash) {throw "Mismatch $installed"}
}
python -c "import wave; w=wave.open('silence.wav','wb'); w.setparams((1,2,16000,0,'NONE','NONE')); w.writeframes(bytes(64000)); w.close()"
$check = Start-Process -FilePath $exe -ArgumentList "--test `"$PWD\silence.wav`"" -WindowStyle Hidden -PassThru -Wait
if ($check.ExitCode -ne 1) {throw "Decoder test returned $($check.ExitCode) instead of no speech"}
$uninstaller = Join-Path $app 'unins000.exe'
$remove = Start-Process -FilePath $uninstaller -ArgumentList $flags -WindowStyle Hidden -PassThru -Wait
if ($remove.ExitCode) { throw 'Uninstall failed' }
Start-Sleep -Seconds 2
foreach ($path in @($desktop,$start,$exe,"$app\model.bin")) {
    if (Test-Path $path) { throw "Uninstall left $path" }
}
Write-Output 'Install, both shortcuts, file hashes, speech decoder and uninstall passed.'
