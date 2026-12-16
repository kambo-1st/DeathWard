param(
    [Parameter(Mandatory)][string]$ReleaseDirectory,
    [Parameter(Mandatory)][string]$OutputDirectory,
    [string]$PlaytestDirectory,
    [string]$LateDirectory
)

# Package a matched game and saves. Never replace a previous run or its saves.
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$release = (Resolve-Path -LiteralPath $ReleaseDirectory).ProviderPath
if ($PlaytestDirectory) {
    $moments = (Resolve-Path -LiteralPath $PlaytestDirectory).ProviderPath
}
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
            if ($mode -eq '--canyon-sites') {
                # The seed 42 trip also exports a descent.png map preview.
                Rename-Item -LiteralPath "$sites\descent.png" -NewName 'descent-start.png'
            }
        }
        & $tests --canyon-bank "$stage\landing"
        if ($LASTEXITCODE) { throw "Stair check failed with code $LASTEXITCODE" }
        if (!(Get-Item -LiteralPath "$stage\landing\landing.save").Length) { throw 'Empty stair checkpoint' }
    } finally { Pop-Location }
    $scenes = [ordered]@{
        'Boundary' = 'inlet'
        'River' = 'ford'
        'Camp' = 'camp'
        'Crowd' = 'crowd'
        'Fireplaces' = 'fires'
        'Route' = 'route'
        'Northwest' = 'northwest'
        'Descent' = 'descent'
        'Pursuit' = 'pursuit'
        'Perch' = 'perch'
        'Span' = 'span'
        'Chute' = 'chute'
        'Falls' = 'falls'
        'Shore' = 'shore'
    }
    if ($PlaytestDirectory) {
        # Check the on-disk files against this game build before including
        # recordings from a different directory in the playable release.
        $extra = [ordered]@{
            'Dust' = '42-1-drift'
            'Guardian' = '42-1-boss'
            'Rail Yard' = '38-3-boss'
            'Tether' = '81-4-tether'
        }
        if (Test-Path -LiteralPath "$moments\canyon-play-42\floor-1-outlaw.save" -PathType Leaf) {
            $extra['Outlaws'] = '42-1-outlaw'
        }
        $manifest = Join-Path $scratch 'moments.txt'
        $extra.Values | Set-Content -LiteralPath $manifest -Encoding ASCII
        Push-Location -LiteralPath $release
        try {
            & $tests --canyon-checkpoints $moments $manifest
            if ($LASTEXITCODE) { throw "Saved encounter verification failed with code $LASTEXITCODE" }
        } finally { Pop-Location }
        foreach ($name in $extra.Keys) {
            $seed, $floor, $scene = $extra[$name] -split '-', 3
            $source = if ($scene -eq 'drift') { 'canyon-play-air\wind.save' }
                      else { "canyon-play-$seed\floor-$floor-$scene.save" }
            # Play Outlaws uses the singular site ID shared by both launchers.
            $key = if ($scene -eq 'outlaw') { 'outlaw' }
                   else { $name.ToLowerInvariant().Replace(' ', '-') }
            Copy-Item -LiteralPath (Join-Path $moments $source) -Destination "$sites\$key.save"
            $scenes[$name] = $key
        }
    }
    foreach ($name in $scenes.Keys) {
        $save = Join-Path $sites ($scenes[$name] + '.save')
        if (!(Get-Item -LiteralPath $save).Length) { throw "Empty checkpoint for $name" }
        Copy-Item -LiteralPath "$PSScriptRoot\play-canyon-ford.cmd" -Destination "$stage\Play $name.cmd"
    }
    if ($LateDirectory) {
        $late = (Resolve-Path -LiteralPath $LateDirectory).ProviderPath
        $slots = Join-Path $PSScriptRoot 'canyon-late-slots.txt'
        $check = Join-Path $scratch 'late.txt'
        @((Get-Content -LiteralPath $slots)) + '42-7-entry-5' | Set-Content -LiteralPath $check -Encoding ASCII
        Push-Location -LiteralPath $release
        try {
            & $tests --canyon-checkpoints $late $check
            if ($LASTEXITCODE) { throw "Late-floor checkpoint verification failed with code $LASTEXITCODE" }
        } finally { Pop-Location }
        New-Item -ItemType Directory -Path "$stage\late" | Out-Null
        $index = 0
        foreach ($key in Get-Content -LiteralPath $slots) {
            $seed, $floor, $scene = $key -split '-', 3
            $suffix = if ($scene -eq 'start') { '' } else { "-$scene" }
            $slot = (++$index) % 10
            Copy-Item -LiteralPath "$late\canyon-play-$seed\floor-$floor$suffix.save" -Destination "$stage\late\$slot.save"
        }
        if ($index -ne 10) { throw 'Expected ten late-floor checkpoints' }
        Copy-Item -LiteralPath "$late\canyon-play-42\floor-7-entry-5.save" -Destination "$sites\ambush.save"
        Copy-Item -LiteralPath "$PSScriptRoot\play-canyon-ford.cmd" -Destination "$stage\Play Ambush.cmd"
        Copy-Item -LiteralPath "$PSScriptRoot\play-canyon-late.cmd" -Destination "$stage\Play Late Floors.cmd"
    }
    Copy-Item -LiteralPath "$PSScriptRoot\play-canyon.cmd" -Destination "$stage\Play Canyon.cmd"
    Copy-Item -LiteralPath "$PSScriptRoot\play-canyon-stair.cmd" -Destination "$stage\Play Stair.cmd"
    Copy-Item -LiteralPath "$PSScriptRoot\play-canyon-crossing.cmd" -Destination "$stage\Play Crossing.cmd"
    Copy-Item -LiteralPath "$PSScriptRoot\play-canyon-sites.cmd" -Destination "$stage\Play Heights.cmd"
    Copy-Item -LiteralPath "$PSScriptRoot\..\docs\reports\dust-devils\minimap\presets" -Destination $stage -Recurse
    Copy-Item -LiteralPath "$PSScriptRoot\play-canyon-layout.cmd" -Destination "$stage\Play Layout.cmd"
    Copy-Item -LiteralPath "$PSScriptRoot\play-canyon-layout.cmd" -Destination "$stage\Play Cutbank.cmd"
    Copy-Item -LiteralPath "$PSScriptRoot\play-canyon-layout.cmd" -Destination "$stage\Play Junction.cmd"
    Copy-Item -LiteralPath "$PSScriptRoot\play-wide-canyon.cmd" -Destination "$stage\Play Wide Canyon.cmd"
    if ($PlaytestDirectory -and $LateDirectory) {
        Copy-Item -LiteralPath "$PSScriptRoot\play-canyon-review.cmd" -Destination "$stage\Play Review.cmd"
    }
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
