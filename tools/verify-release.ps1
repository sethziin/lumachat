$ErrorActionPreference='Stop'
$taskRoot=Split-Path $PSScriptRoot
Set-Location -LiteralPath $taskRoot
$taskHeader=Get-Content -LiteralPath (Join-Path $taskRoot 'version.h') -Raw
$taskParts=foreach($taskPart in @('MAJOR','MINOR','PATCH')){if($taskHeader -notmatch "(?m)^#define LUMA_VERSION_$taskPart ([0-9]+)\r?$"){throw 'Invalid version.h'};$Matches[1]}
$taskVersion=$taskParts -join '.'
$taskResults=Join-Path $taskRoot ('tests\results\release-'+$taskVersion)
New-Item -ItemType Directory -Path $taskResults -Force | Out-Null
cmd /c build.cmd test *> (Join-Path $taskResults 'decoder.log')
if($LASTEXITCODE -ne 0){throw 'Build/decoder tests failed; see decoder.log'}
$taskProcess=Start-Process -FilePath (Join-Path $taskRoot 'build\LumaChat.exe') -ArgumentList '--ui-test' -WorkingDirectory $taskResults -WindowStyle Hidden -PassThru
if(!$taskProcess.WaitForExit(30000)){throw 'UI tests did not finish; inspect the test instance'}
Copy-Item -LiteralPath (Join-Path $taskResults 'LumaChat-test.log') -Destination (Join-Path $taskResults 'ui.log') -Force
$taskUi=Get-Content -LiteralPath (Join-Path $taskResults 'ui.log') -Raw
if($taskUi -notmatch 'UI_INTEGRATION_RESULT failures=0' -or $taskUi -match '(?m)^FAIL '){throw 'UI tests failed; see ui.log'}
Write-Output ('Build and tests passed for '+$taskVersion)

