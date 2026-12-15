param(
    [Parameter(Mandatory)][string]$ReleaseDirectory,
    [Parameter(Mandatory)][string]$OutputDirectory
)

# Package a matched game and saves. Never replace a previous run or its saves.
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$release = (Resolve-Path -LiteralPath $ReleaseDirectory).ProviderPath
$output = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputDirectory)
$tests = Join-Path $release 'deathward_gds_tests.exe'
foreach ($file in @('deathward.exe', 'deathward_gds_tests.exe', 'assets\gds\preset.json')) {
    if (!(Test-Path -LiteralPath (Join-Path $release $file) -PathType Leaf)) {
        throw "Missing $file under $release"
    }
}
if (Test-Path -LiteralPath $output) { throw "Choose a new review directory. $output already exists." }
$stage = "$output.pending-$([guid]::NewGuid().ToString('N'))"
$bin = Join-Path $stage 'cmake\Release'
$sites = Join-Path $stage 'sites'
$scratch = Join-Path $stage 'temp'
$oldTemp = $env:TEMP
$oldTmp = $env:TMP
try {
    New-Item -ItemType Directory -Path $bin, $sites, $scratch | Out-Null
    $env:TEMP = $env:TMP = $scratch
    Push-Location -LiteralPath $release
    try {
        foreach ($mode in @('--canyon-ford', '--canyon-sites', '--canyon-travel-review')) {
            & $tests $mode $sites
            if ($LASTEXITCODE) { throw "$mode failed with code $LASTEXITCODE" }
        }
        & $tests --canyon-bank "$stage\landing"
        if ($LASTEXITCODE) { throw "Stair check failed with code $LASTEXITCODE" }
        if (!(Get-Item -LiteralPath "$stage\landing\landing.save").Length) { throw 'Empty stair checkpoint' }
    } finally { Pop-Location }
    $scenes = [ordered]@{
        'Boundary' = 'inlet'
        'River' = 'ford'
        'Camp' = 'camp'
        'Fireplaces' = 'fires'
        'Route' = 'route'
        'Falls' = 'falls'
        'Shore' = 'shore'
    }
    foreach ($name in $scenes.Keys) {
        $save = Join-Path $sites ($scenes[$name] + '.save')
        if (!(Get-Item -LiteralPath $save).Length) { throw "Empty checkpoint for $name" }
        Copy-Item -LiteralPath "$PSScriptRoot\play-canyon-ford.cmd" -Destination "$stage\Play $name.cmd"
    }
    Copy-Item -LiteralPath "$PSScriptRoot\play-canyon.cmd" -Destination "$stage\Play Canyon.cmd"
    Copy-Item -LiteralPath "$PSScriptRoot\play-canyon-stair.cmd" -Destination "$stage\Play Stair.cmd"
    Copy-Item -LiteralPath "$PSScriptRoot\play-canyon-crossing.cmd" -Destination "$stage\Play Crossing.cmd"
    Copy-Item -LiteralPath "$PSScriptRoot\play-canyon-sites.cmd" -Destination "$stage\Play Heights.cmd"
    Copy-Item -LiteralPath "$PSScriptRoot\..\docs\reports\dust-devils\minimap\presets" -Destination $stage -Recurse
    Copy-Item -LiteralPath "$PSScriptRoot\play-canyon-layout.cmd" -Destination "$stage\Play Layout.cmd"
    Copy-Item -LiteralPath "$PSScriptRoot\play-wide-canyon.cmd" -Destination "$stage\Play Wide Canyon.cmd"
    Copy-Item -LiteralPath "$release\deathward.exe" -Destination $bin
    Copy-Item -LiteralPath "$release\assets" -Destination $bin -Recurse
    Remove-Item -LiteralPath $scratch -Recurse -Force
    [IO.Directory]::Move($stage, $output)
    Write-Output "Playable canyon review in $output"
} finally {
    $env:TEMP = $oldTemp
    $env:TMP = $oldTmp
    if (Test-Path -LiteralPath $stage) { Remove-Item -LiteralPath $stage -Recurse -Force }
}
