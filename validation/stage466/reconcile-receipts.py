#!/usr/bin/env python3
"""Reconcile stage466 evidence; direct executable results are not shared-library results."""
import hashlib, json
from pathlib import Path
v=Path(__file__).resolve().parent; old=v.parent/'stage465'; root=v.parent.parent
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
identity=json.loads((v.parent/'stage464/build-identity.json').read_text())
h=identity['sha256']; assert sha(root/identity['library'])==h
assert sha(root/'src/engine.cpp')==identity['source_sha256']
registry=json.loads((v/'registry.json').read_text()); cases={c for group in registry.values() for c in group}; assert len(cases)==589
assert sha(v/'registry.json')==sha(old/'registry.json')
fixtures={str(p.relative_to(v.parent)) for p in v.parent.rglob('*.initial')}; assert len(fixtures)==433
prior_r=set((old/'replay-qualified-paths.txt').read_text().splitlines()); prior_n=set((old/'fresh-passed-tests.txt').read_text().splitlines()); assert len(prior_r)==323 and len(prior_n)==106
new_r=set(); batches=[]
for log in sorted(v.glob('replay-batch[0-9]*.log')):
    request=log.with_suffix('.txt').read_text().splitlines(); assert len(request)==len(set(request)) and set(request)<=fixtures-prior_r
    seen=set(); counts={'PASS':0,'TIMEOUT':0,'FAIL':0}
    for line in log.read_text().splitlines():
        status,path,*rest=line.split(' '); assert status in counts and path in request and path not in seen
        seen.add(path); counts[status]+=1
        if status=='PASS': assert not rest and path not in new_r; new_r.add(path)
    rc=int(log.with_suffix('.exit').read_text()); assert rc!=0 or (len(seen)==len(request) and counts['PASS']==len(request))
    batches.append(dict(log=log.name,sha256=sha(log),outer_exit=rc,requested=len(request),completed=len(seen),counts=counts,missing=len(request)-len(seen)))
all_r=prior_r|new_r

def native(d,inventory,expected_names,expected_hash,expected_lib):
    meta=json.loads((d/'run.json').read_text()); assert meta['inventory_sha256']==sha(inventory)
    assert meta['shared_library_sha256']==expected_lib
    assert set(meta['requested'])==expected_names and len(meta['requested'])==len(expected_names)
    inv={t['name']:t for t in json.loads(inventory.read_text())['tests']}; seen=set(); passed=set(); rows=[]
    for line in (d/'results.jsonl').read_text().splitlines():
        r=json.loads(line); name=r['name']; assert name in expected_names and name not in seen
        seen.add(name); assert r['command']==inv[name]['command'] and r['executable_sha256']==expected_hash
        assert (d/(name+'.log')).is_file()
        if r['status']=='PASS': assert r['returncode']==0; passed.add(name)
        rows.append(r)
    return passed,rows,expected_names-seen
sustain_sha=sha(v/'linux-x86_64/sustainability_stress')
linked,linked_rows,linked_missing=native(v/'sustainability-receipts',old/'ctest-inventory.json',{'sustainability_recovery_tests'},sustain_sha,h)
assert not linked&prior_n
all_n=prior_n|linked
di=json.loads((v/'direct-build-identity.json').read_text()); assert di['compile_exit']==0 and di['engine_sha256']==identity['source_sha256'] and di['translation_unit_sha256']==sha(root/di['translation_unit']) and di['registry_sha256']==sha(v/'registry.json')
assert sha(root/di['executable'])==di['executable_sha256']
direct,direct_rows,direct_missing=native(v/'direct-receipts',v/'ctest-inventory.json',set(registry['physical_bridge_atomic_tests']),di['executable_sha256'],None)
assert not direct&all_n
fi=json.loads((v/'frontier-build-identity.json').read_text()); assert fi['compile_exit']==0 and fi['engine_sha256']==identity['source_sha256'] and fi['translation_unit_sha256']==sha(root/fi['translation_unit']) and fi['registry_sha256']==sha(v/'registry.json')
assert sha(root/fi['executable'])==fi['executable_sha256']
frontier,frontier_rows,frontier_missing=native(v/'frontier-receipts',v/'frontier-inventory.json',set(registry['structural_frontier_compaction_tests']),fi['executable_sha256'],None)
assert not frontier&(all_n|direct)
for name,items in [('replay-qualified-paths.txt',all_r),('replay-outstanding-paths.txt',fixtures-all_r),('fresh-passed-tests.txt',all_n),('direct-qualified-tests.txt',direct),('direct-outstanding-tests.txt',set(registry['physical_bridge_atomic_tests'])-direct),('frontier-qualified-tests.txt',frontier),('frontier-outstanding-tests.txt',set(registry['structural_frontier_compaction_tests'])-frontier),('outstanding-tests.txt',cases-all_n-direct-frontier)]:
    (v/name).write_text(''.join(p+'\n' for p in sorted(items)))
report=dict(library_sha256=h,source_sha256=identity['source_sha256'],prior_replay_passed=len(prior_r),new_replay_passed=len(new_r),cumulative_replay_passed=len(all_r),replay_remaining=len(fixtures-all_r),replay_batches=batches,prior_linked_passed=len(prior_n),new_linked_passed=len(linked),cumulative_linked_passed=len(all_n),direct_passed=len(direct),direct_remaining=len(registry['physical_bridge_atomic_tests'])-len(direct),frontier_passed=len(frontier),frontier_remaining=len(registry['structural_frontier_compaction_tests'])-len(frontier),frontier_executable_sha256=fi['executable_sha256'],frontier_missing=sorted(frontier_missing),frontier_results=frontier_rows,combined_registered_passed=len(all_n|direct|frontier),native_remaining=len(cases-all_n-direct-frontier),direct_executable_sha256=di['executable_sha256'],linked_missing=sorted(linked_missing),direct_missing=sorted(direct_missing),linked_results=linked_rows,direct_results=direct_rows)
(v/'receipt-summary.json').write_text(json.dumps(report,indent=2)+'\n'); print({k:x for k,x in report.items() if k not in ('replay_batches','linked_results','direct_results','frontier_results')})
