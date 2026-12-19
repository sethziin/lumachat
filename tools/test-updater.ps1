$ErrorActionPreference='Stop'
$taskRoot=Split-Path $PSScriptRoot
Set-Location -LiteralPath $taskRoot
cmd /c tools\build-updater-tests.cmd
if($LASTEXITCODE -ne 0){throw 'Updater tests did not compile'}
python tools\test-updater.py
if($LASTEXITCODE -ne 0){throw 'Updater integration tests failed'}
