$ErrorActionPreference='Stop'
$run=Join-Path $PSScriptRoot 'run.ps1'
# Sequential desktop workloads; no concurrent benchmark or compilation.
& $run -Name 'live-entry-off-1' -Binary control -Room 0 -Detail 0 -Gpu 0 -Visibility 0
& $run -Name 'live-entry-on-1' -Binary control -Room 0 -Detail 0 -Gpu 0 -Visibility 1
& $run -Name 'live-busy-off-1' -Binary control -Detail 0 -Gpu 0 -Visibility 0
& $run -Name 'live-busy-on-1' -Binary control -Detail 0 -Gpu 0 -Visibility 1
& $run -Name 'live-busy-on-2' -Binary control -Detail 0 -Gpu 0 -Visibility 1
& $run -Name 'live-busy-off-2' -Binary control -Detail 0 -Gpu 0 -Visibility 0
& $run -Name 'live-entry-on-2' -Binary control -Room 0 -Detail 0 -Gpu 0 -Visibility 1
& $run -Name 'live-entry-off-2' -Binary control -Room 0 -Detail 0 -Gpu 0 -Visibility 0
& $run -Name 'frozen-busy-off' -Binary control -Detail 0 -Gpu 0 -Visibility 0 -Frozen 1
& $run -Name 'frozen-busy-on' -Binary control -Detail 0 -Gpu 0 -Visibility 1 -Frozen 1
& $run -Name 'fixed-busy-off' -Binary control -Detail 0 -Gpu 0 -Visibility 0 -Fixed 1
& $run -Name 'fixed-busy-on' -Binary control -Detail 0 -Gpu 0 -Visibility 1 -Fixed 1
& $run -Name 'profile-entry-on' -Room 0 -Visibility 1
& $run -Name 'profile-busy-on' -Visibility 1

# Preserved committed pose-cache binary, same ten-argument harness CLI.
& $run -Name 'baseline-entry' -Binary baseline -Room 0 -Detail 0 -Gpu 0 -Visibility 1
& $run -Name 'baseline-busy' -Binary baseline -Detail 0 -Gpu 0 -Visibility 1
