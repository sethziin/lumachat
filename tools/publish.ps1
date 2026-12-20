param([string]$Deliveries='')
$ErrorActionPreference='Stop'
$taskRoot=Split-Path $PSScriptRoot
Set-Location -LiteralPath $taskRoot
& .\tools\verify-release.ps1
& .\tools\test-updater.ps1
python tools\test-single-instance.py
if($LASTEXITCODE -ne 0){throw 'Single instance tests failed'}
if($Deliveries){python tools\release.py --deliveries $Deliveries}else{python tools\release.py}
if($LASTEXITCODE -ne 0){throw 'Packaging failed'}
python tools\prepare-update.py
if($LASTEXITCODE -ne 0){throw 'Asset preparation failed'}
& .\tools\sign-update.ps1 -Manifest build\update-payload.json -Output site\public\stable\update.json
npx.cmd --yes wrangler@4.176.0 deploy --config site\wrangler.jsonc
if($LASTEXITCODE -ne 0){throw 'Cloudflare deploy failed; the previous channel remains in service'}
cmd /c tools\verify-published.cmd
if($LASTEXITCODE -ne 0){throw 'Public release verification failed; check deployed manifest and executable'}
Write-Output 'Stable update channel published. Push the reviewed source/tag to GitHub separately.'
