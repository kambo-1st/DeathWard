from pathlib import Path
import hashlib,json,re,subprocess
root=Path(__file__).resolve().parents[3];r=Path(__file__).resolve().parent
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
protected=json.loads((r/'unchanged-inputs.json').read_text())
for name,digest in protected.items():assert sha(root/name)==digest,name
old=json.loads((r/'previous-build.json').read_text());assert sha(Path(old['path']))==old['sha256']
assert (r/'build.exit').read_text().strip()=='0'
assert (r/'segmented-final-test.exit').read_text().strip()=='0'
results={}
for name in ['ctest.log','fixture-tests.log','segmented-final-test.log']:
 for test,status in re.findall(r'Test\s+#\d+: (\S+)\s+\.+\s*(Passed|\*\*\*Failed)',(r/name).read_text()):
  results[test]={'status':'pass' if status=='Passed' else 'fail','log':name}
assert len(results)==12,results
assert [name for name,item in results.items() if item['status']=='fail']==['floor_progression'],results
parent=json.loads((r/'parent-verification.json').read_text())
assert parent['results']['tuff-parent']['exit']==1
assert 'supplier bodies preserve exact mandatory approaches' in (r/'tuff-parent.log').read_text()
assert (r/'seed153.log').read_bytes()==(r/'seed153-parent.log').read_bytes()
assert parent['results']['tuff-parent']['source_sha256']==sha(root/'tests/segmented_boss_tests.cpp')
assert parent['results']['seed153-parent']['source_sha256']==sha(r/'seed153-diagnostic.cpp')
changed=subprocess.check_output(['git','diff','--name-only','--','src','tests'],cwd=root,text=True).splitlines()
subprocess.run(['git','diff','--check'],cwd=root,check=True)
out={'parent':'fc6a3930','native_build':'pass','suites':results,'passing_suites':11,'open_suites':1,
     'tuff_scales':[.75,1,1.5],'peep_seconds':[37.5833,34.2333,36.2],'peep_final_half_hearts':[3,1,1],
     'peep_kit':'Historical direct Simulation: six half-hearts,24 internal damage,no bombs,no god mode; not main-game balance acceptance',
     'protected_inputs_passed':len(protected),'previous_binary_verified':True,'parent_tuff_regression_fails':True,'parent_shop_diagnostic_identical':True,
     'changed_source_hashes':{name:sha(root/name) for name in changed},'snapshot_headers_or_fields_changed':any('Snapshot' in name for name in changed),
     'human_acceptance':False,'committed':False,'remaining':['seed153 floor2 room8 shop navigation','broader native parity','full-floor human acceptance','cross-build saves'],
     'optimization':'deferred'}
assert not out['snapshot_headers_or_fields_changed']
(r/'verification.json').write_text(json.dumps(out,indent=2)+'\n')
print(json.dumps({'passed':11,'open':1,'protected':len(protected),'parent_checks':'pass'}))
