#requires -Version 7.2
[CmdletBinding()]
param([switch]$Test, [switch]$TestOnly, [switch]$Render, [switch]$HardwareTestBuild)
$ErrorActionPreference = 'Stop'
$version = '0.1.0'
$root = $PSScriptRoot
$name = "RiffmasterBridge-$version-win-x64"
$vg = Join-Path $root 'vendor\ViGEmClient'
$gi = Join-Path $root 'vendor\Microsoft.GameInput.4.1.327'
$kit = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Windows Kits\10'
$vswhere = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'Install Visual Studio with Desktop development with C++.' }
$vc = (Get-ChildItem -Directory -LiteralPath (Join-Path $vs 'VC\Tools\MSVC') | Sort-Object { [version]$_.Name } -Descending |
    Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName 'bin\Hostx64\x64\cl.exe') } | Select-Object -First 1).FullName
$ver = (Get-ChildItem -Directory -LiteralPath "$kit\Include" | Where-Object { $_.Name -match '^10\.0\.\d+\.\d+$' } |
    Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1).Name
if (!$vc -or !$ver) { throw 'An x64 C++ compiler and a Windows SDK are required.' }
$inc = Join-Path $kit "Include\$ver"
$cl = Join-Path $vc 'bin\Hostx64\x64\cl.exe'
$rc = Join-Path $kit "bin\$ver\x64\rc.exe"
$destination = Join-Path $root 'release'
$prior = @{TEMP=$env:TEMP;TMP=$env:TMP;INCLUDE=$env:INCLUDE;LIB=$env:LIB;CL=$env:CL;LINK=$env:LINK;PATH=$env:PATH}
$parent = [IO.Path]::GetFullPath([IO.Path]::GetTempPath()).TrimEnd('\')
$id = 'RiffBridge-build-' + [guid]::NewGuid().ToString('N')
$work = [IO.Path]::Combine($parent,$id)
$owner = Join-Path $work 'owner.json'
function Assert-ToolResult([string]$label) {
    if ($LASTEXITCODE -ne 0) { throw "$label failed with exit code $LASTEXITCODE" }
}
function Publish-File([string]$path) {
    if (!(Test-Path -LiteralPath $destination)) { [void](New-Item -ItemType Directory -Path $destination) }
    if ((Get-Item -LiteralPath $destination).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Choose a local release folder.' }
    $to = Join-Path $destination ([IO.Path]::GetFileName($path))
    if ((Test-Path -LiteralPath $to) -and ((Get-Item -LiteralPath $to).Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        throw 'Refusing to overwrite a linked file.'
    }
    Copy-Item -LiteralPath $path -Destination $to -Force
    Write-Output ("Built " + [IO.Path]::GetFileName($to))
}

$flags = @('/nologo','/O2','/std:c++17','/permissive-','/MT','/utf-8','/EHsc','/guard:cf','/DNDEBUG','/DUNICODE','/D_UNICODE','/W4','/WX')
$links = @('/incremental:no','/dynamicbase','/nxcompat','/highentropyva','/guard:cf','/opt:ref','/opt:icf','/Brepro',
    'kernel32.lib','advapi32.lib','ole32.lib','setupapi.lib','user32.lib','cfgmgr32.lib','version.lib','shell32.lib',
    'gdiplus.lib','gdi32.lib','comctl32.lib','dwmapi.lib')
[void](New-Item -ItemType Directory -Path $work)
$pushed = $false
try {
    @{root=$root;run=$id;pid=$PID;created=[datetime]::UtcNow.ToString('o');started=(Get-Process -Id $PID).StartTime.ToUniversalTime().ToString('o')} |
        ConvertTo-Json | Set-Content -LiteralPath $owner -Encoding utf8
    $env:INCLUDE = "$root\src;$gi;$vg\include;$vg\src;$vc\include;$inc\ucrt;$inc\um;$inc\shared;$inc\winrt"
    $env:LIB = "$vc\lib\x64;$kit\Lib\$ver\ucrt\x64;$kit\Lib\$ver\um\x64"
    $env:PATH = "$kit\bin\$ver\x64;$vc\bin\Hostx64\x64;" + $env:PATH
    $env:TEMP = $env:TMP = $work
    $env:CL = $env:LINK = $null
    Push-Location -LiteralPath $work
    $pushed = $true
    if ($Test -or $TestOnly) {
        & $cl @flags "$root\src\mapping.cpp" "$root\tests\test_mapping.cpp" /Fetest-mapping.exe /link @links
        Assert-ToolResult 'Mapping test build'
        & "$work\test-mapping.exe"
        Assert-ToolResult 'Mapping tests'
        & $cl @flags "$root\src\system_checks.cpp" "$root\tests\test_checks.cpp" /Fetest-checks.exe /link @links
        Assert-ToolResult 'Setup test build'
        & "$work\test-checks.exe"
        Assert-ToolResult 'Setup tests'
    }
    if ($Render) {
        & $cl @flags "$root\src\system_checks.cpp" "$root\src\presentation.cpp" "$root\tests\render.cpp" /Ferender.exe /link @links
        Assert-ToolResult 'Preview build'
        foreach ($i in 0..5) {
            & "$work\render.exe" $i "$work\view.png"
            Assert-ToolResult 'Preview'
            Write-Output ('IMAGE'+$i+'='+[Convert]::ToBase64String([IO.File]::ReadAllBytes("$work\view.png")))
        }
    }
    if (!$TestOnly) {
        & $cl /nologo /W2 /std:c++17 /EHsc /MT /O2 /utf-8 /DUNICODE /D_UNICODE /DNDEBUG /guard:cf /c "$vg\src\ViGEmClient.cpp" /Fovigem.obj
        Assert-ToolResult 'ViGEm SDK'
        if ($HardwareTestBuild) {
            & $cl @flags "$root\src\mapping.cpp" "$root\src\bridge.cpp" "$root\src\controller.cpp" "$root\tests\hardware.cpp" vigem.obj /FeRiffmasterBridgeTest.exe /link @links "$gi\GameInput.lib"
            Assert-ToolResult 'Hardware check build'
            Publish-File "$work\RiffmasterBridgeTest.exe"
        } else {
            & "$root\tools\icon.ps1" -OutputFile "$work\bridge.ico"
            & $rc /nologo /c65001 /i "$work" /fo bridge.res "$root\src\bridge.rc"
            Assert-ToolResult 'Resources'
            $sources = @('bridge','controller','main','mapping','presentation','system_checks') | ForEach-Object { "$root\src\$_.cpp" }
            & $cl @flags $sources vigem.obj bridge.res "/Fe$name.exe" /link @links "$gi\GameInput.lib" /subsystem:windows /manifest:embed /manifestuac:no "/manifestinput:$root\src\app.manifest"
            Assert-ToolResult 'Riffmaster Bridge'
            $info = (Get-Item -LiteralPath "$work\$name.exe").VersionInfo
            if ($info.ProductVersion -cne $version -or $info.FileVersion -cne $version -or
                $info.OriginalFilename -cne "$name.exe" -or $info.IsPreRelease -ne $version.Contains('-')) {
                throw 'Desktop release metadata does not match the build version.'
            }
            Publish-File "$work\$name.exe"
        }
    }
} finally {
    if ($pushed) { Pop-Location }
    foreach ($key in $prior.Keys) { [Environment]::SetEnvironmentVariable($key,$prior[$key],'Process') }
    $safe = (Test-Path -LiteralPath $owner) -and ((Get-Content -LiteralPath $owner -Raw|ConvertFrom-Json).run -eq $id) -and
        ((Get-Item -LiteralPath $work).FullName -eq [IO.Path]::Combine($parent,$id)) -and
        (((Get-Item -LiteralPath $work).Attributes -band [IO.FileAttributes]::ReparsePoint) -eq 0) -and
        !(Get-ChildItem -LiteralPath $work -Recurse -Force -Attributes ReparsePoint)
    if (!$safe) { throw "Could not verify ownership of temporary build directory $work" }
    for ($retry=0; $retry -lt 5; $retry++) {
        try {Remove-Item -LiteralPath $work -Recurse -Force -ErrorAction Stop;break}
        catch {if ($retry -eq 4) {throw};Start-Sleep -Milliseconds 350}
    }
    if (Test-Path -LiteralPath $work) { throw "Temporary build cleanup failed for $work" }
}
