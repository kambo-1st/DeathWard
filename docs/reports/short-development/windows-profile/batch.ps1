$ErrorActionPreference='Stop'
$root='C:\Users\bohus\AppData\Local\Roughshod\short-dev-profile'
Copy-Item "$root\control.exe" "$root\deathward.exe"
& "$root\run.ps1" -Name live-busy-control-1 -Binary deathward -Detail 0 -Gpu 0
& "$root\run.ps1" -Name live-entry-profile-1 -Room 0
& "$root\run.ps1" -Name frozen-busy-control-1 -Binary deathward -Detail 0 -Gpu 0 -Frozen 1
& "$root\run.ps1" -Name frozen-busy-profile-1 -Frozen 1
& "$root\run.ps1" -Name frozen-low-profile-1 -Frozen 1 -Width 960 -Height 600
& "$root\run.ps1" -Name frozen-high-profile-1 -Frozen 1 -Width 1920 -Height 1200
& "$root\run.ps1" -Name live-busy-profile-2
& "$root\run.ps1" -Name live-entry-control-1 -Binary deathward -Detail 0 -Gpu 0 -Room 0
& "$root\run.ps1" -Name frozen-low-control-1 -Binary deathward -Detail 0 -Gpu 0 -Frozen 1 -Width 960 -Height 600
& "$root\run.ps1" -Name frozen-high-control-1 -Binary deathward -Detail 0 -Gpu 0 -Frozen 1 -Width 1920 -Height 1200
