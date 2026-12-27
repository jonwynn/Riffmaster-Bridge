#requires -Version 7.2
[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
$release = Join-Path $root 'release'
$version = '0.1.0'
$stem = "RiffmasterBridge-$version-win-x64"
$desktop = "$stem.exe"
$destination = Join-Path $release "$stem.zip"
if ((Get-Item -LiteralPath $release).Attributes -band [IO.FileAttributes]::ReparsePoint) {
    throw 'Choose a local release folder.'
}

# Only these files ship. Build products, bench logs and other downloads stay out of the ZIP.
$files = [ordered]@{
    $desktop = Join-Path $release $desktop
    'START HERE.html' = Join-Path $root 'START HERE.html'
    'README.md' = Join-Path $root 'README.md'
    'CHANGELOG.md' = Join-Path $root 'CHANGELOG.md'
    'THIRD-PARTY-NOTICES.txt' = Join-Path $root 'THIRD-PARTY-NOTICES.txt'
    'docs/bridge.png' = Join-Path $root 'docs\bridge.png'
    'docs/BUILDING.md' = Join-Path $root 'docs\BUILDING.md'
}
foreach ($path in $files.Values) {
    $file = Get-Item -LiteralPath $path
    if ($file.PSIsContainer -or !$file.Length -or ($file.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        throw "Invalid package input $($file.Name)."
    }
}
$info = (Get-Item -LiteralPath $files[$desktop]).VersionInfo
if ($info.ProductVersion -cne $version -or $info.IsPreRelease -ne $version.Contains('-') -or
    $info.OriginalFilename -cne $desktop -or $info.CompanyName -cne 'jonw_CH') {
    throw 'Build the matching desktop release first.'
}

# CreateNew preserves any previously published archive with this version.
$stream = [IO.File]::Open($destination, [IO.FileMode]::CreateNew, [IO.FileAccess]::ReadWrite, [IO.FileShare]::None)
$verified = $false
try {
    $zip = [IO.Compression.ZipArchive]::new($stream, [IO.Compression.ZipArchiveMode]::Create, $true)
    try {
        foreach ($name in $files.Keys) {
            [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $files[$name], $name)
        }
    } finally { $zip.Dispose() }

    $stream.Position = 0
    $zip = [IO.Compression.ZipArchive]::new($stream, [IO.Compression.ZipArchiveMode]::Read, $true)
    try {
        if ($zip.Entries.Count -ne $files.Count) { throw 'Unexpected portable file count.' }
        foreach ($name in $files.Keys) {
            $inputFile = $zip.GetEntry($name).Open()
            try { $hash = (Get-FileHash -InputStream $inputFile -Algorithm SHA256).Hash }
            finally { $inputFile.Dispose() }
            if ($hash -ne (Get-FileHash -LiteralPath $files[$name] -Algorithm SHA256).Hash) {
                throw "Packaged file differs from $name."
            }
        }
        $verified = $true
    } finally { $zip.Dispose() }
} finally {
    $stream.Dispose()
    if (!$verified) { Remove-Item -LiteralPath $destination -Force }
}
Write-Output "Verified $($files.Count) portable files in $stem.zip"
Write-Output ("Portable ZIP SHA-256 " + (Get-FileHash -LiteralPath $destination).Hash)
