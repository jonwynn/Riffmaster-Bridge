#requires -Version 7.2
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$WorkRoot,
    [Parameter(Mandatory)][string]$DesktopFile,
    [Parameter(Mandatory)][string]$SetupFile
)
$ErrorActionPreference='Stop'
$run = Get-Content -Raw -LiteralPath (Join-Path $WorkRoot 'owner.json') | ConvertFrom-Json
if ($run.pid -ne $PID -or $run.run -notmatch '^RiffBridge-setup-[a-f0-9]{32}$' -or
   $run.run -ne (Split-Path -Leaf $WorkRoot) -or $env:TEMP -ne $WorkRoot -or
   (Get-Item -LiteralPath $WorkRoot).FullName -ne $WorkRoot -or
   ((Get-Item -LiteralPath $WorkRoot).Attributes -band [IO.FileAttributes]::ReparsePoint)) {
    throw 'Use the installer build script to allocate an isolated test directory.'
}
function Invoke-SetupCheck([string]$Name,[string]$InputOptions,[switch]$VerifyOnly) {
    $log = Join-Path $WorkRoot "$Name.log"
    $testDir=Join-Path $WorkRoot $Name
    if (Test-Path -LiteralPath $testDir) {throw 'An empty staging directory is required.'}
    $program = Join-Path $WorkRoot 'BridgeSetupTest.exe'
    if ($VerifyOnly) {
        $program = Join-Path $WorkRoot $SetupFile
        $InputOptions = '/VERIFYONLY'
    }
    $argsList = '/SP- /NORESTART /NOICONS /SUPPRESSMSGBOXES /VERYSILENT ' +
                '/LOG="' + $log + '" /DIR="' + $testDir + '" ' + $InputOptions
    $process = Start-Process -FilePath $program -WorkingDirectory $WorkRoot -WindowStyle Hidden -PassThru -ArgumentList $argsList
    if (!$process.WaitForExit(45000)) {throw "Installer check did not exit for $Name"}
    if (!(Test-Path -LiteralPath $log)) {throw "No installer log for $Name. Exit $($process.ExitCode)."}
    $body = Get-Content -Raw -LiteralPath $log
    $tail = (($body -split '\r?\n' | Select-Object -Last 14) -join [Environment]::NewLine)
    if ($body.Contains('Requesting Windows approval') -and !$body.Contains('SIMULATED_')) {throw 'Unexpected prerequisite call.'}
    if ($VerifyOnly) {
        if ($body -notmatch 'RIFFMASTER_PACKAGE_VERIFIED' -or $body.Contains('COMPONENTS_COMPLETE') -or
            (Test-Path -LiteralPath $testDir)) {throw "The release bundle check failed. $tail"}
        Write-Host ([regex]::Match($body,'Detected GameInput=.+').Value)
        Write-Host 'PASS release setup verified both publisher binaries and the desktop SHA-256 without installing.'
    }
    [pscustomobject]@{log=$body;folder=$testDir;exit=$process.ExitCode;tail=$tail}
}
function Test-ComponentPath([string]$name, [string]$options, [string]$calls,
                            [string]$stopReason='', [bool]$reboot=$false) {
    $case = Invoke-SetupCheck $name $options
    $invoked = ([regex]::Matches($case.log, 'SIMULATED_([GV])') | ForEach-Object { $_.Groups[1].Value }) -join ''
    if ($invoked -ne $calls) {throw "$name expected '$calls' but observed '$invoked'. $($case.tail)"}
    if ($stopReason) {
        if ($case.exit -eq 0 -or $case.log -notmatch ('SETUP_STOP .+' + $stopReason) -or
            (Test-Path -LiteralPath (Join-Path $case.folder $DesktopFile))) {throw "Failed stop check for $name. $($case.tail)"}
    } else {
        $state = if ($reboot) {'on'} else {'off'}
        if ($case.exit -ne 0 -or !$case.log.Contains("SHARED_COMPONENTS_COMPLETE reboot=$state") -or
            !$case.log.Contains('VERSION_CHECKS_PASSED')) {throw "Setup check failed for $name. $($case.tail)"}
        $files = @($DesktopFile,'README.md','CHANGELOG.md','THIRD-PARTY-NOTICES.txt','START HERE.html',
                    'docs\bridge.png','docs\BUILDING.md',
                    'Licenses\GameInput-License.txt','Licenses\GameInput-Notice.txt','Licenses\ViGEmBus-License.txt')
        $actual = @(Get-ChildItem -LiteralPath $case.folder -File -Recurse -Force)
        if ($actual.Count -ne $files.Count) {throw "Unexpected installed file count in simulation $name."}
        foreach ($entry in $files) {
            $source = Join-Path $WorkRoot (Split-Path -Leaf $entry)
            $copy = Join-Path $case.folder $entry
            if ((Get-FileHash -LiteralPath $source).Hash -ne (Get-FileHash -LiteralPath $copy).Hash) {
                throw "Unexpected $entry content in $name."
            }
        }
    }
    Write-Output "PASS $name"
}

Test-ComponentPath 'already-present' '/READY=GVD /REQUEST=GV' ''
Test-ComponentPath 'nothing-accepted' '' ''
Test-ComponentPath 'both-selected' '/REQUEST=GV' 'GV'
Test-ComponentPath 'only-runtime-missing' '/READY=V /REQUEST=GV' 'G'
Test-ComponentPath 'only-driver-missing' '/READY=GD /REQUEST=GV' 'V'
Test-ComponentPath 'runtime-only' '/REQUEST=G' 'G'
Test-ComponentPath 'driver-only' '/REQUEST=V' 'V'
Test-ComponentPath 'permission-declined' '/REQUEST=GV /RUNTIMERC=1223' 'G' 'cancelled'
Test-ComponentPath 'installer-cancelled' '/REQUEST=GV /DRIVERRC=1602' 'GV' 'cancelled'
Test-ComponentPath 'installer-busy' '/REQUEST=GV /RUNTIMERC=1618' 'G' '1618'
Test-ComponentPath 'driver-error' '/REQUEST=GV /DRIVERRC=1603' 'GV' '1603'
Test-ComponentPath 'success-without-registration' '/REQUEST=GV /UNDETECTED=1' 'G' 'not reported'
Test-ComponentPath 'restart-request' '/REQUEST=GV /DRIVERRC=3010' 'GV' '' $true
$null = Invoke-SetupCheck 'read-only' '' -VerifyOnly
