param([string]$Checkpoint="Windows\Corner\campaign.save")
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot\..\..").Path
$game=Join-Path $root "Windows\Release\deathward.exe"
$save=Join-Path $root $Checkpoint
$bytes=[IO.File]::ReadAllBytes($save)
$text=[Text.Encoding]::ASCII.GetString($bytes)
$binary=[Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($game))
$start=$text.IndexOf('ROUGHSHOD CANYON 3')
if($start -lt 0){throw 'Missing canyon checkpoint'}
$ids=[regex]::Matches($text.Substring($start,180),'[a-f0-9]{64}')
if($ids.Count -ne 2){throw 'Missing checkpoint identifiers'}
foreach ($id in $ids) {
 if(!$binary.Contains($id.Value)){throw "Windows game and checkpoint disagree on $($id.Value). Rebuild the checkpoint helper after the game finishes building, then regenerate the review checkpoint."}
}
Write-Output "Windows game contains both checkpoint identifiers. Launch Play Bend 9.cmd to verify the game resumes."
