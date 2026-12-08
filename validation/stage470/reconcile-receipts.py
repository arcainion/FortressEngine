#!/usr/bin/env python3
"""Stage470: reconcile clean registered receipts; standalone probes are separate."""
import json,hashlib,re
from pathlib import Path
v=Path(__file__).resolve().parent;root=v.parent.parent;old=v.parent/'stage469'
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
registry=json.loads((v/'registry.json').read_text());cases={n for ns in registry.values() for n in ns};assert len(cases)==589 and sha(v/'registry.json')==sha(old/'registry.json')
identity=json.loads((v.parent/'stage464/build-identity.json').read_text());h=identity['sha256'];assert sha(root/identity['library'])==h and sha(root/'src/engine.cpp')==identity['source_sha256']
prior=cases-set((old/'outstanding-tests.txt').read_text().splitlines());assert len(prior)==268
replays=set((old/'replay-qualified-paths.txt').read_text().splitlines());assert len(replays)==433 and replays=={str(p.relative_to(v.parent)) for p in v.parent.rglob('*.initial')}
ids=json.loads((v/'build-identities.json').read_text());assert ids['engine_sha256']==identity['source_sha256'] and ids['library_sha256']==h
for b in ids['executables'].values():
 assert sha(root/b['path'])==b['sha256'] and all(sha(root/p)==s for p,s in b['source_hashes'].items())
new=set();groups={}
for label,invname,reqname in [('direct','ctest-inventory.json','direct-cases.txt'),('scan','ctest-inventory.json','scan-cases.txt'),('access','ctest2-inventory.json','access-cases.txt')]:
 d=v/(label+'-receipts');inv=v/invname
 if not (d/'run.json').is_file():continue
 meta=json.loads((d/'run.json').read_text());req=set((v/reqname).read_text().splitlines());assert req<=cases-prior and set(meta['requested'])==req and len(meta['requested'])==len(req) and meta['inventory_sha256']==sha(inv) and meta['shared_library_sha256']==h
 cmds={t['name']:t.get('command') for t in json.loads(inv.read_text())['tests']};seen=set();passed=set();rows=[]
 for line in (d/'results.jsonl').read_text().splitlines():
  r=json.loads(line);name=r['name'];assert name in req and name not in seen;seen.add(name);assert r['command']==cmds[name] and (d/(name+'.log')).is_file();exe=Path(r['command'][0]).name;assert r['executable_sha256']==ids['executables'][exe]['sha256']
  if r['status']=='PASS':assert r['returncode']==0;passed.add(name)
  rows.append(r)
 assert not new&passed;new|=passed;groups[label]={'requested':len(req),'passed':len(passed),'missing':sorted(req-seen),'rows':rows}
for name,items in [('fresh-passed-tests.txt',prior|new),('new-qualified-tests.txt',new),('outstanding-tests.txt',cases-prior-new),('replay-qualified-paths.txt',replays),('replay-outstanding-paths.txt',set())]:(v/name).write_text(''.join(n+'\n' for n in sorted(items)))
# Standalone probes have independent executable identities, not registered cases.
probes={}
receipt_path=v/'probe-receipts.json'
if receipt_path.is_file():
 for r in json.loads(receipt_path.read_text()):
  name=r['name']; assert name not in probes
  side,slot=r['side'],r['slot']; assert side in (32,128,256) and slot in (0,1)
  assert name==f"scaled{side}-{'secondary' if slot else 'primary'}"
  expected_exe='scaled_secondary_project' if slot else 'scaled_active_project'
  expected_log=v/(name+'.log'); expected_exit=v/(name+'.exit')
  assert r['executable']==expected_exe and r['executable_sha256']==ids['executables'][expected_exe]['sha256']
  assert r['log_sha256']==sha(expected_log) and r['returncode']==int(expected_exit.read_text().strip())
  assert r['argv']==[ids['executables'][expected_exe]['path'],'validation/stage456/fixtures/topology_control.expected',str(side),str(slot)]
  log=expected_log.read_text(); workers={32:10,128:100,256:1000}[side]; cells=side*side*(12 if side==32 else side//4)
  ready_line=re.search(r'ready slot=(\d+) wall=(\d+) kit=(\d+) peer=(\d+)',log)
  probes[name]=bool(r['returncode']==0 and f'embedded geometry audit PASS cells={cells} workers={workers}' in log and ready_line and int(ready_line[1])==slot and int(ready_line[3])==4+slot and ready_line[2]!=ready_line[4] and 'canonical input PASS bytes=' in log and 'full rollback PASS' in log and 'PASS scaled naturally admitted concurrent project late rollback and complete retry equality' in log)
  assert r['returncode']!=0 or probes[name],name
report=dict(library_sha256=h,source_sha256=identity['source_sha256'],cumulative_replay_passed=len(replays),prior_native_passed=len(prior),new_native_passed=len(new),combined_registered_passed=len(prior|new),native_remaining=len(cases-prior-new),groups=groups,standalone_probes=probes)
(v/'receipt-summary.json').write_text(json.dumps(report,indent=2)+'\n');print({k:x for k,x in report.items() if k!='groups'})
