#!/usr/bin/env python3
"""Reconcile v4.59 and v4.60 frozen-binary evidence; no cross-binary credit."""
import hashlib,json
from pathlib import Path
v=Path(__file__).resolve().parent; p=v.parent/'stage464'; root=v.parent.parent
sha=lambda f:hashlib.sha256(f.read_bytes()).hexdigest()
identity=json.loads((p/'build-identity.json').read_text()); h=identity['sha256']; assert sha(root/identity['library'])==h; assert sha(root/'src/engine.cpp')==identity['source_sha256']
fixtures={str(f.relative_to(v.parent)) for f in v.parent.rglob('*.initial')}; assert len(fixtures)==433
registry=json.loads((p/'registry.json').read_text()); cases={c for cs in registry.values() for c in cs}; assert len(cases)==589
oldreplay=set((p/'replay-qualified-paths.txt').read_text().splitlines()); oldnative=set((p/'fresh-passed-tests.txt').read_text().splitlines()); assert len(oldreplay)==150 and len(oldnative)==69
newreplay=set(); replay_batches=[]
for log in sorted(v.glob('replay-batch[0-9]*.log')):
    req=set(log.with_suffix('.txt').read_text().splitlines()); seen=set(); counts={'PASS':0,'FAIL':0,'TIMEOUT':0}
    for line in log.read_text().splitlines():
        status,rel,*rest=line.split(' '); assert status in counts and rel in req and rel not in seen; seen.add(rel); counts[status]+=1
        if status=='PASS':
            assert not rest and rel not in oldreplay and rel not in newreplay; newreplay.add(rel)
    replay_batches.append({'log':log.name,'sha256':sha(log),'requested':len(req),'completed':len(seen),'counts':counts,'missing_receipts':len(req-seen),'outer_exit':int(log.with_suffix('.exit').read_text())})
newnative=set(); native_results=[]
for d in (v/'linked-receipts',v/'native-retry'):
    meta=json.loads((d/'run.json').read_text()); assert meta['shared_library_sha256']==h
    for line in (d/'results.jsonl').read_text().splitlines():
        r=json.loads(line); n=r['name']; assert n in meta['requested'] and n in cases
        native_results.append({'name':n,'status':r['status'],'returncode':r['returncode']})
        if r['status']=='PASS':
            assert r['returncode']==0 and n not in oldnative and n not in newnative; newnative.add(n)
allreplay=oldreplay|newreplay; allnative=oldnative|newnative; assert allreplay<=fixtures and allnative<=cases
for name,items in [('replay-qualified-paths.txt',allreplay),('replay-outstanding-paths.txt',fixtures-allreplay),('fresh-passed-tests.txt',allnative),('outstanding-tests.txt',cases-allnative)]:
    (v/name).write_text('\n'.join(sorted(items))+'\n')
report={'library_sha256':h,'source_sha256':identity['source_sha256'],'prior_native_passed':len(oldnative),'new_native_passed':len(newnative),'cumulative_native_passed':len(allnative),'native_remaining':len(cases-allnative),'prior_replay_passed':len(oldreplay),'new_replay_passed':len(newreplay),'cumulative_replay_passed':len(allreplay),'replay_remaining':len(fixtures-allreplay),'replay_batches':replay_batches,'native_results':native_results,'full_queue_receipt':(v/'full-queue.log').read_text().strip(),'full_queue_batch_exit':int((v/'full-queue.exit').read_text())}
(v/'receipt-summary.json').write_text(json.dumps(report,indent=2)+'\n'); print({k:r for k,r in report.items() if k not in ('replay_batches','native_results')})
