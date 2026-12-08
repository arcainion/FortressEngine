"""Aggregate all CTest JUnit evidence and assert the frozen native release gate.
Usage: python validation/stage371-summary.py /absolute/build/path
Returns nonzero for any failed, skipped or unexecuted registered case or missing executable.
"""
import collections, csv, hashlib, json, pathlib, re, shlex, sys, xml.etree.ElementTree as ET
root=pathlib.Path(__file__).resolve().parent; build=pathlib.Path(sys.argv[1]).resolve()
inv=[]
for line in (build/'CTestTestfile.cmake').read_text().splitlines():
 m=re.match(r'add_test\(\[=\[(.*?)\]=\] (.*)\)$',line)
 if m: inv.append((m.group(1),shlex.split(m.group(2))))
all_attempts=collections.defaultdict(list)
files=sorted(root.glob('stage371-*-results.xml'),key=lambda p:(ET.parse(p).getroot().get('timestamp',''),p.name))
for p in files:
 for t in ET.parse(p).iter('testcase'):
  if t.find('skipped') is not None: status='NOT_RUN'
  elif t.find('failure') is not None or t.find('error') is not None: status='FAIL'
  else: status='PASS'
  all_attempts[t.attrib['name']].append(dict(status=status,seconds=float(t.get('time',0)),evidence=p.name))
registered={n for n,_ in inv}; assert not(set(all_attempts)-registered),'unexpected tests in evidence'
rows=[]
for name,cmd in inv:
 attempts=all_attempts[name]; latest=attempts[-1] if attempts else dict(status='NOT_RUN',seconds=0,evidence=''); rows.append(dict(name=name,target=pathlib.Path(cmd[0]).name,built=pathlib.Path(cmd[0]).is_file(),status=latest['status'],attempts=len(attempts),seconds=latest['seconds'],evidence=latest['evidence']))
with (root/'stage371-test-register.csv').open('w',newline='') as f:
 w=csv.DictWriter(f,fieldnames=rows[0].keys());w.writeheader();w.writerows(rows)
(root/'stage371-test-attempts.json').write_text(json.dumps(all_attempts,indent=2)+'\n')
counts=dict(collections.Counter(r['status'] for r in rows)); targets={r['target'] for r in rows}; built={r['target'] for r in rows if r['built']}
cm=(root.parent/'CMakeLists.txt').read_text(); configured={x for x in re.findall(r'add_executable\((\S+)\s+',cm)}; compiled=sorted(t for t in configured if (build/t).is_file())
replay=[json.loads(l) for l in (root/'stage371-replay-results.jsonl').read_text().splitlines()]; replay_counts=dict(collections.Counter(r['status'] for r in replay)); fixture_count=len(list(root.rglob('*.initial')))
summary=dict(registered_tests=len(rows),native_results=counts,registered_targets=len(targets),built_registered_targets=len(built),configured_executable_targets=len(configured),built_executable_targets=len(compiled),first_failures=[n for n,a in all_attempts.items() if a and a[0]['status']!='PASS'],retried_passes=[n for n,a in all_attempts.items() if len(a)>1 and a[-1]['status']=='PASS' and any(x['status']!='PASS' for x in a[:-1])],replay_results=replay_counts,retained_fixture_count=fixture_count,sum_latest_test_seconds=round(sum(r['seconds'] for r in rows),3))
(root/'stage371-summary.json').write_text(json.dumps(summary,indent=2)+'\n');print(json.dumps(summary,indent=2));
with (root/'stage371-executable-hashes.txt').open('w') as f:
 for name in compiled+['libFortressEngine.so']:
  p=build/name
  if p.is_file():f.write(f'{hashlib.sha256(p.read_bytes()).hexdigest()}  {name}\n')
sys.exit(0 if counts.get('PASS')==len(rows) and len(compiled)==len(configured) and replay_counts.get('PASS')==fixture_count else 1)
