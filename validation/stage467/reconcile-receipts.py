#!/usr/bin/env python3
"""Consolidate stage467 direct test receipts, retaining frozen ELF and prior direct identities."""
import hashlib,json
from pathlib import Path
v=Path(__file__).resolve().parent; root=v.parent.parent; old=v.parent/'stage466'
sha=lambda p: hashlib.sha256(p.read_bytes()).hexdigest()
registry=json.loads((v/'registry.json').read_text()); cases={c for group in registry.values() for c in group}; assert len(cases)==589
assert sha(v/'registry.json')==sha(old/'registry.json')
identity=json.loads((v.parent/'stage464/build-identity.json').read_text()); h=identity['sha256']; assert sha(root/identity['library'])==h and sha(root/'src/engine.cpp')==identity['source_sha256']
prior_n=cases-set((old/'outstanding-tests.txt').read_text().splitlines()); assert len(prior_n)==180
prior_r=set((old/'replay-qualified-paths.txt').read_text().splitlines()); assert len(prior_r)==433 and prior_r=={str(p.relative_to(v.parent)) for p in v.parent.rglob('*.initial')}
new=set(); results={}; groups=json.loads((v/'direct-build-identities.json').read_text())
for group,b in groups.items():
    assert b['engine_sha256']==identity['source_sha256'] and b['compile_exit']==0
    assert sha(root/b['translation_unit'])==b['translation_unit_sha256'] and sha(root/b['executable'])==b['executable_sha256']
    d=v/(group+'-receipts'); inv=v/b['inventory']; meta=json.loads((d/'run.json').read_text()); assert meta['inventory_sha256']==sha(inv) and meta['shared_library_sha256']==h
    req=set((v/b['case_list']).read_text().splitlines()); assert req==set(registry[b['target']]) and req<=cases-prior_n and len(meta['requested'])==len(req) and set(meta['requested'])==req
    cmds={t['name']:t.get('command') for t in json.loads(inv.read_text())['tests']}; seen=set(); passed=set(); rows=[]
    for line in (d/'results.jsonl').read_text().splitlines():
        r=json.loads(line); name=r['name']; assert name in req and name not in seen; seen.add(name)
        assert r['command']==cmds[name] and Path(r['command'][0]).name==b['target'] and r['executable_sha256']==b['executable_sha256'] and (d/(name+'.log')).is_file()
        if r['status']=='PASS': assert r['returncode']==0; passed.add(name)
        rows.append(r)
    assert not new&passed; new|=passed
    results[group]={'requested':len(req),'passed':len(passed),'missing':sorted(req-seen),'rows':rows,'direct_executable_sha256':b['executable_sha256']}
    (v/(group+'-qualified-tests.txt')).write_text(''.join(n+'\n' for n in sorted(passed)))
for name,items in [('replay-qualified-paths.txt',prior_r),('replay-outstanding-paths.txt',set()),('fresh-passed-tests.txt',prior_n|new),('new-direct-qualified-tests.txt',new),('outstanding-tests.txt',cases-prior_n-new)]: (v/name).write_text(''.join(n+'\n' for n in sorted(items)))
report=dict(library_sha256=h,source_sha256=identity['source_sha256'],cumulative_replay_passed=len(prior_r),prior_native_passed=len(prior_n),new_direct_passed=len(new),combined_registered_passed=len(prior_n|new),native_remaining=len(cases-prior_n-new),groups=results)
(v/'receipt-summary.json').write_text(json.dumps(report,indent=2)+'\n'); print({k:x for k,x in report.items() if k!='groups'})
