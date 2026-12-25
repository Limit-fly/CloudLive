$ErrorActionPreference='Stop'
$homeDir=Join-Path $env:USERPROFILE '.android\CloudLive'
New-Item -ItemType Directory -Force -Path $homeDir | Out-Null
$env:CLOUDLIVE_KEYSTORE=Join-Path $homeDir 'release.p12'
$secret=Join-Path $homeDir 'password.dpapi'
if (!(Test-Path $secret)) {
    if (Test-Path $env:CLOUDLIVE_KEYSTORE) {throw 'Restore the signing password first.'}
    $bytes=New-Object byte[] 36
    [Security.Cryptography.RandomNumberGenerator]::Create().GetBytes($bytes)
    ConvertTo-SecureString ([Convert]::ToBase64String($bytes)) -AsPlainText -Force | ConvertFrom-SecureString | Set-Content $secret
 } elseif ((Test-Path (Join-Path $homeDir 'signed')) -and !(Test-Path $env:CLOUDLIVE_KEYSTORE)) {
    throw 'Restore the original release.p12 before signing.'
}
try {
    $protected=Get-Content $secret | ConvertTo-SecureString
    $env:CLOUDLIVE_STORE_PASS=[Net.NetworkCredential]::new('', $protected).Password
    python -X utf8 "$PSScriptRoot\build.py"
    if($LASTEXITCODE){throw 'Android build failed'}
    Set-Content (Join-Path $homeDir 'signed') 'CloudLive'
} finally {
    Remove-Item Env:\CLOUDLIVE_STORE_PASS -ErrorAction SilentlyContinue
}
