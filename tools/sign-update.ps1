param([switch]$Initialize,[string]$Manifest,[string]$Output)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Security
$taskRoot=Split-Path $PSScriptRoot
$taskKeyDir=Join-Path $env:LOCALAPPDATA 'LumaChatPublisher'
$taskKeyPath=Join-Path $taskKeyDir 'signing-key.dpapi'
New-Item -ItemType Directory -Path $taskKeyDir -Force | Out-Null
if(!(Test-Path -LiteralPath $taskKeyPath)){
 if(!$Initialize){throw 'Publisher key missing. Restore its backup; do not rotate the key for an existing channel.'}
 $taskSigner=[Security.Cryptography.ECDsaCng]::new(256)
 $taskPrivate=$taskSigner.Key.Export([Security.Cryptography.CngKeyBlobFormat]::EccPrivateBlob)
 $taskProtected=[Security.Cryptography.ProtectedData]::Protect($taskPrivate,$null,[Security.Cryptography.DataProtectionScope]::CurrentUser)
 [IO.File]::WriteAllBytes($taskKeyPath,$taskProtected)
 [Array]::Clear($taskPrivate,0,$taskPrivate.Length)
}else{
 $taskPrivate=[Security.Cryptography.ProtectedData]::Unprotect([IO.File]::ReadAllBytes($taskKeyPath),$null,[Security.Cryptography.DataProtectionScope]::CurrentUser)
 $taskKey=[Security.Cryptography.CngKey]::Import($taskPrivate,[Security.Cryptography.CngKeyBlobFormat]::EccPrivateBlob)
 $taskSigner=[Security.Cryptography.ECDsaCng]::new($taskKey)
 [Array]::Clear($taskPrivate,0,$taskPrivate.Length)
}
$taskSigner.HashAlgorithm=[Security.Cryptography.CngAlgorithm]::Sha256
$taskPublic=$taskSigner.Key.Export([Security.Cryptography.CngKeyBlobFormat]::EccPublicBlob)
$taskHeader="#pragma once`n// Public verification key only; the private key stays outside the repository.`nstatic const unsigned char UpdatePublicKey[]={"+(($taskPublic|ForEach-Object { '0x{0:x2}' -f $_ }) -join ',')+"};`n"
$taskPublicPath=Join-Path $taskRoot 'update_public_key.h'
if($Initialize){[IO.File]::WriteAllText($taskPublicPath,$taskHeader,[Text.UTF8Encoding]::new($false))}
if($Manifest){
 if(!$Output){throw 'Output is required'}
 $taskPayload=[IO.File]::ReadAllText((Resolve-Path -LiteralPath $Manifest))
 $taskBytes=[Text.Encoding]::UTF8.GetBytes($taskPayload)
 $taskSignature=$taskSigner.SignData($taskBytes)
 if(!$taskSigner.VerifyData($taskBytes,$taskSignature)){throw 'Signature self-check failed'}
 $taskEnvelope=@{payload=$taskPayload;signature=([BitConverter]::ToString($taskSignature).Replace('-','').ToLowerInvariant())}|ConvertTo-Json -Compress
 [IO.File]::WriteAllText([IO.Path]::GetFullPath($Output),$taskEnvelope,[Text.UTF8Encoding]::new($false))
}
$taskSigner.Dispose()
Write-Output 'Publisher key ready. Only the public key/signature were exported.'
