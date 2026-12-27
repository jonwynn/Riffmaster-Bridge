#requires -Version 7.2
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Destination, [switch]$VerifyOnly)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$dest = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Destination)
$gameName = 'GameInputRedist.msi'
$driverName = 'ViGEmBus_1.22.0_x64_x86_arm64.exe'
$nuget = 'https://api.nuget.org/v3-flatcontainer/microsoft.gameinput/4.1.327/microsoft.gameinput.4.1.327.nupkg'
$driverUrl = 'https://github.com/nefarius/ViGEmBus/releases/download/v1.22.0/' + $driverName
$packageHash = '356BCE505E679284497F78B72C675AE69B766562651FC6B35E05DCC454ECCC95'
$pins = [ordered]@{
    'GameInputRedist.msi' = '724C844F104F7B06B2966E7FC5CF053C21D022565B0BB8DEFF5F6FD35C673A19'
    'ViGEmBus_1.22.0_x64_x86_arm64.exe' = '89220A7865076B342892F98865F3499FB7C4CFD673159E89D352C360FD014C6A'
    'GameInput-License.txt' = '9E61041BACA79359E84E2135450137655E19FFF59FB490701970EF68833EB42E'
    'GameInput-Notice.txt' = '3576E0A79A82E02ED70706ABB27254B0BEB6F0D1C3414A6A335D58F69A3FA1CB'
}
function Assert-ReleaseInput([string]$path, [string]$expected, [string]$signer='') {
    if (!(Test-Path -LiteralPath $path -PathType Leaf) -or
        ((Get-Item -LiteralPath $path).Attributes -band [IO.FileAttributes]::ReparsePoint) -or
        (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $expected) {
        throw "Missing or changed release input $([IO.Path]::GetFileName($path))."
    }
    if ($signer) {
        $sig = Get-AuthenticodeSignature -LiteralPath $path
        if ($sig.Status -ne 'Valid' -or $sig.SignerCertificate.Thumbprint -ne $signer -or !$sig.TimeStamperCertificate) {
            throw "Unexpected or invalid signature for $([IO.Path]::GetFileName($path))."
        }
        Write-Output ('Verified ' + [IO.Path]::GetFileName($path) + ' from ' +
            $sig.SignerCertificate.GetNameInfo([Security.Cryptography.X509Certificates.X509NameType]::SimpleName, $false))
    }
}
function Test-ReleaseInputs([string]$path) {
    foreach ($key in $pins.Keys) {
        $signer = switch ($key) {
            'GameInputRedist.msi' { '3299B8814227C197629707881382511A0A5703E8' }
            'ViGEmBus_1.22.0_x64_x86_arm64.exe' { '1F431092EC96A80B41AB5317F53AC02EA6F9B89B' }
            default { '' }
        }
        Assert-ReleaseInput (Join-Path $path $key) $pins[$key] $signer
    }
}
if ($VerifyOnly) { Test-ReleaseInputs $dest; return }
if (Test-Path -LiteralPath $dest) { throw 'Select a new dependency directory or use -VerifyOnly.' }
$parent = [IO.Path]::GetFullPath([IO.Path]::GetTempPath()).TrimEnd('\')
$id = 'RiffBridge-vendor-' + [guid]::NewGuid().ToString('N')
$work = Join-Path $parent $id
$owner = Join-Path $work 'owner.json'
[void](New-Item -Path $work -ItemType Directory)
try {
    @{run=$id;root=$PSScriptRoot;pid=$PID;created=[datetime]::UtcNow.ToString('o')
      started=(Get-Process -Id $PID).StartTime.ToUniversalTime().ToString('o')} |
        ConvertTo-Json | Set-Content -LiteralPath $owner -Encoding utf8
    $pkg = Join-Path $work 'gameinput.nupkg'
    Invoke-WebRequest -Uri $nuget -UseBasicParsing -OutFile $pkg -TimeoutSec 90
    Assert-ReleaseInput $pkg $packageHash
    $zip = [IO.Compression.ZipFile]::OpenRead($pkg)
    try {
        $entries = @{'redist/GameInputRedist.msi'=$gameName;'LICENSE.txt'='GameInput-License.txt';'NOTICE.txt'='GameInput-Notice.txt'}
        foreach ($p in $entries.Keys) {
            [IO.Compression.ZipFileExtensions]::ExtractToFile($zip.GetEntry($p),(Join-Path $work $entries[$p]))
        }
    } finally { $zip.Dispose() }
    Invoke-WebRequest -Uri $driverUrl -UseBasicParsing -OutFile (Join-Path $work $driverName) -TimeoutSec 90
    Test-ReleaseInputs $work
    [void](New-Item -ItemType Directory -Path $dest)
    foreach ($p in $pins.Keys) {
        [IO.File]::Copy((Join-Path $work $p),(Join-Path $dest $p),$false)
    }
} finally {
    if (!(Test-Path -LiteralPath $owner) -or (Get-Content -Raw -LiteralPath $owner | ConvertFrom-Json).run -ne $id -or
        (Get-Item -LiteralPath $work).FullName -ne [IO.Path]::Combine($parent,$id) -or
        ((Get-Item -LiteralPath $work).Attributes -band [IO.FileAttributes]::ReparsePoint) -or
        (Get-ChildItem -LiteralPath $work -Force -Recurse -Attributes ReparsePoint)) { throw 'Could not verify the temporary download directory.' }
    Remove-Item -LiteralPath $work -Recurse -Force
    if (Test-Path -LiteralPath $work) {throw 'Dependency staging cleanup failed.'}
}
