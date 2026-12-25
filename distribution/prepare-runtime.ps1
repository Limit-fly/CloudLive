$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$bootstrap = Join-Path $root 'build\MicrosoftEdgeWebview2Setup.exe'
if (!(Test-Path -LiteralPath $bootstrap)) {
    Invoke-WebRequest -UseBasicParsing -Uri 'https://go.microsoft.com/fwlink/p/?LinkId=2124703' -OutFile $bootstrap
}
function Assert-MicrosoftSignature([string]$file) {
    $signature = Get-AuthenticodeSignature -LiteralPath $file
    if ($signature.Status -ne 'Valid' -or $signature.SignerCertificate.Subject -notmatch '^CN=Microsoft (Corporation|Windows Software Compatibility Publisher), O=Microsoft Corporation,') {
        throw "Missing or invalid Microsoft signature: $file"
    }
}
Assert-MicrosoftSignature $bootstrap
if (!$env:VCToolsRedistDir) {throw 'Build from the x64 Visual Studio developer environment.'}
$crt = Get-ChildItem -LiteralPath (Join-Path $env:VCToolsRedistDir 'x64') -Directory -Filter 'Microsoft.VC*.CRT' |
    Sort-Object Name -Descending | Select-Object -First 1
if (!$crt) {throw 'Visual C++ x64 redistributable files are missing.'}
$app = Join-Path $root 'app'
New-Item -ItemType Directory -Force -Path $app | Out-Null
foreach ($file in 'msvcp140.dll','msvcp140_1.dll','vcruntime140.dll','vcruntime140_1.dll') {
    $src = Join-Path $crt.FullName $file
    Assert-MicrosoftSignature $src
    Copy-Item -LiteralPath $src -Destination $app -Force
}
