"""Reuse the baseline workload/guards; select detailed or control binary."""
from pathlib import Path
root=Path(__file__).resolve().parents[3]
source=(root/'docs/reports/first-floor-performance/run_probe.py').read_text()
old="binary=Path('/tmp/deathward-first-floor-performance/deathward-performance')"
new="binary=Path(os.environ['DW_PROFILE_BINARY']) if os.getenv('DW_PROFILE_BINARY') else Path('/tmp/deathward-first-floor-performance/deathward-performance') if os.getenv('DW_PROFILE_CONTROL') else Path('/tmp/deathward-first-floor-render-profile/deathward-profile')"
assert old in source
source=source.replace(old,new)
source=source.replace("'vblank_mode'","'vblank_mode','DW_PROFILE_BINARY','DW_PROFILE_CONTROL','DW_PROFILE_SYNC_TARGETS'")
exec(compile(source,str(root/'docs/reports/first-floor-performance/run_probe.py'),'exec'),{'__file__':__file__,'__name__':'__main__'})
