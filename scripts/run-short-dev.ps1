param(
    [string]$Executable = (Join-Path (Split-Path -Parent $PSScriptRoot) 'build\Release\deathward.exe'),
    [Parameter(ValueFromRemainingArguments = $true)][string[]]$GameArguments
)
$ErrorActionPreference = 'Stop'
if (!(Test-Path -LiteralPath $Executable -PathType Leaf)) {
    throw "Build deathward first, or pass -Executable with the path to your development build."
}
& $Executable --short-dev @GameArguments
exit $LASTEXITCODE
