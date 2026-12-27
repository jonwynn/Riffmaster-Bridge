#requires -Version 7.2
[CmdletBinding()]
param(
    [string]$CompilerPath = (Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Inno Setup 6\ISCC.exe'),
    [switch]$CheckOnly,
    [switch]$CompileOnly
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$release = Join-Path $root 'release'
$deps = Join-Path $PSScriptRoot 'redist'
$stem = 'RiffmasterBridge-0.1.0-win-x64'
$exe = $stem + '.exe'
$setup = $stem + '-Setup.exe'
$target = Join-Path $release $setup
$compiler = (Resolve-Path -LiteralPath $CompilerPath).ProviderPath
if (!(Test-Path -LiteralPath "$release\$exe" -PathType Leaf)) {throw 'Build the desktop program first.'}
if ((Get-Item -LiteralPath $release).Attributes -band [IO.FileAttributes]::ReparsePoint) {throw 'Choose a local release folder.'}
if (!$CheckOnly -and !$CompileOnly -and (Test-Path -LiteralPath $target)) {throw 'The final setup file already exists.'}
$compilerSig = Get-AuthenticodeSignature -LiteralPath $compiler
if ($compilerSig.Status -ne 'Valid' -or $compilerSig.SignerCertificate.Subject -notmatch '^CN=Pyrsys B\.V\.,') {
    throw 'Expected the signed Inno Setup 6.7 compiler.'
}
& "$PSScriptRoot\Get-Redistributables.ps1" -Destination $deps -VerifyOnly
$desktopHash = (Get-FileHash -LiteralPath "$release\$exe" -Algorithm SHA256).Hash
$parent = [IO.Path]::GetFullPath([IO.Path]::GetTempPath()).TrimEnd('\')
$id = 'RiffBridge-setup-' + [guid]::NewGuid().ToString('N')
$work = Join-Path $parent $id
$owner = Join-Path $work 'owner.json'
$oldTemp = $env:TEMP
$oldTmp = $env:TMP

function Build-Installer([bool]$Simulated) {
    $argsList = @('/Q',"/DPayload=$work","/DDesktopHash=$desktopHash","/O$work")
    if ($Simulated) { $argsList += '/DSetupTest=1' }
    & $compiler @argsList "$PSScriptRoot\setup.iss"
    if ($LASTEXITCODE -ne 0) { throw "Inno Setup returned $LASTEXITCODE." }
}
[void](New-Item -ItemType Directory -Path $work)
try {
    @{run=$id;root=$root;pid=$PID;created=[datetime]::UtcNow.ToString('o')
      started=(Get-Process -Id $PID).StartTime.ToUniversalTime().ToString('o')} |
        ConvertTo-Json | Set-Content -LiteralPath $owner -Encoding utf8
    $env:TEMP = $env:TMP = $work
    $docs = @('README.md','CHANGELOG.md','START HERE.html','THIRD-PARTY-NOTICES.txt')
    foreach ($doc in $docs) { Copy-Item -LiteralPath (Join-Path $root $doc) -Destination $work }
    foreach ($doc in 'bridge.png','BUILDING.md') {
        Copy-Item -LiteralPath (Join-Path $root "docs\$doc") -Destination $work
    }
    Copy-Item -LiteralPath "$release\$exe" -Destination $work
    Copy-Item -LiteralPath "$PSScriptRoot\ViGEmBus-License.txt" -Destination $work
    $redist = @('GameInputRedist.msi','ViGEmBus_1.22.0_x64_x86_arm64.exe','GameInput-License.txt','GameInput-Notice.txt')
    foreach ($payload in $redist) {
        Copy-Item -LiteralPath (Join-Path $deps $payload) -Destination $work
    }
    if ((Get-FileHash -LiteralPath "$work\$exe").Hash -ne $desktopHash) {throw 'Desktop binary changed during staging.'}
    if ((Get-FileHash -LiteralPath "$work\ViGEmBus-License.txt").Hash -ne '3959F6CA50466675190590DFD024585744B6456AE7D39A3222E6550D62882586') {
        throw 'Changed driver license.'
    }
    $intro = @(
        'Riffmaster Bridge includes two optional Windows packages.'
        'Review the original terms below. No shared component will be installed unless you select it.'
        'The Microsoft terms apply to Microsoft GameInput. The BSD license applies to ViGEmBus.'
        'Setup leaves shared components installed when you remove Riffmaster Bridge.'
    ) -join [Environment]::NewLine
    $terms = @($intro, (Get-Content -Raw -LiteralPath "$work\GameInput-License.txt"),
       (Get-Content -Raw -LiteralPath "$work\GameInput-Notice.txt"),'ViGEmBus 1.22.0',
       (Get-Content -Raw -LiteralPath "$work\ViGEmBus-License.txt"))
    $terms -join ([Environment]::NewLine * 2) | Set-Content "$work\Component-Terms.txt" -Encoding utf8BOM
    & "$root\tools\icon.ps1" -OutputFile "$work\bridge.ico"
    & "$root\tools\setup-art.ps1" -Directory $work
    Build-Installer $true
    Build-Installer $false
    $built = Join-Path $work $setup
    $info = (Get-Item -LiteralPath $built).VersionInfo
    if ($info.IsPreRelease -or $info.ProductVersion.Trim() -ne '0.1.0' -or $info.FileVersion.Trim() -ne '0.1.0' -or
        $info.CompanyName.Trim() -ne 'jonw_CH') {throw 'Unexpected installer version information.'}
    Write-Output "Compiled $setup"
    if (!$CompileOnly) {
        & "$root\tests\test_setup.ps1" -WorkRoot $work -DesktopFile $exe -SetupFile $setup
        if (!$CheckOnly) {
            [IO.File]::Copy($built,$target,$false)
            if ((Get-FileHash -LiteralPath $built).Hash -ne (Get-FileHash -LiteralPath $target).Hash) {throw 'Setup copy differs.'}
            Write-Output ("Verified release file SHA-256 " + (Get-FileHash -LiteralPath $target).Hash)
        }
    }
} finally {
    $env:TEMP = $oldTemp
    $env:TMP = $oldTmp
    if (!(Test-Path -LiteralPath $owner) -or (Get-Content -Raw -LiteralPath $owner | ConvertFrom-Json).run -ne $id -or
        (Get-Item -LiteralPath $work).FullName -ne [IO.Path]::Combine($parent,$id) -or
        ((Get-Item -LiteralPath $work).Attributes -band [IO.FileAttributes]::ReparsePoint) -or
        (Get-ChildItem -LiteralPath $work -Force -Recurse -Attributes ReparsePoint)) {throw 'Installer staging ownership check failed.'}
    for ($n = 0; $n -lt 6; $n++) {
        try { Remove-Item -LiteralPath $work -Recurse -Force -ErrorAction Stop; break }
        catch { if ($n -ge 5) {throw}; Start-Sleep -Milliseconds 400 }
    }
    if (Test-Path -LiteralPath $work) {throw 'Installer staging cleanup failed.'}
}
