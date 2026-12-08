import json, pathlib, shutil, xml.etree.ElementTree as ET, importlib.util, hashlib
root=pathlib.Path('/tmp/fe94/FortressEngine'); here=root/'validation/stage395'; old=root/'validation/stage394'; run=pathlib.Path('/tmp/fe95-run'); build=pathlib.Path('/tmp/fe94-build')
s=importlib.util.spec_from_file_location('verify',here/'verify-frozen-evidence.py');m=importlib.util.module_from_spec(s);s.loader.exec_module(m)
rel=lambda p:p.relative_to(root).as_posix()
files=lambda paths:{rel(p):m.sha(p) for p in paths}
batches=[]
for report in sorted(old.glob('*.xml')):
 name=report.stem; log=old/(name+'.log'); exit=old/(name+'.exit'); rc=int(exit.read_text()); cases=ET.parse(report).findall('.//testcase'); passed=[c.get('name') for c in cases if c.get('status')=='run' and all(c.find(k) is None for k in ('failure','error','skipped'))]; assert rc==0 and len(passed)==len(cases)
 batches.append({'kind':'junit','origin':'v3d.94','report':rel(report),'returncode':rc,'expected':[c.get('name') for c in cases],'passed':passed,'files':files([report,log,exit])})
report=old/'repeated-profile.log'; exit=old/'repeated-profile.exit'; assert int(exit.read_text())==0
batches.append({'kind':'direct','origin':'v3d.94','report':rel(report),'returncode':0,'expected':['structural_closure_repeated_max_profile_tests'],'passed':['structural_closure_repeated_max_profile_tests'],'files':files([report,exit,old/'build-repeat.log',old/'build-repeat.exit'])})
assert {n for b in batches for n in b['passed']}==set((old/'fresh-passed-tests.txt').read_text().splitlines())
for folder in sorted(run.glob('wave-*')):
 result=folder/'result.json'
 if not result.exists():continue
 r=json.loads(result.read_text()); dest=here/'batches'/folder.name; dest.mkdir(parents=True,exist_ok=True)
 for p in [result,folder/'ctest.xml',folder/'ctest.log',run/('build-'+folder.name+'.log')]: shutil.copy2(p,dest/p.name)
 binary_hashes={t:m.sha(build/t) for t in r['targets']}; (dest/'executable-sha256.json').write_text(json.dumps(binary_hashes,indent=2)+'\n')
 batches.append({'kind':'junit','origin':'v3d.95','report':rel(dest/'ctest.xml'),'returncode':r['returncode'],'expected':r['expected'],'passed':r['passed'],'targets':r['targets'],'files':files([p for p in dest.iterdir() if p.is_file()])})
replay={'report':rel(old/'replay.log'),'exit':rel(old/'replay.exit'),'files':files([old/'replay.log',old/'replay.exit'])}
evidence={'input_manifest_sha256':m.sha(here/'freeze-manifest.json'),'batches':batches,'retained_replay':replay}
(here/'evidence-register.json').write_text(json.dumps(evidence,indent=2)+'\n')
summary=m.verify(); (here/'verified-evidence-summary.json').write_text(json.dumps(summary,indent=2)+'\n'); print({k:v for k,v in summary.items() if k not in ('outstanding','pending_targets','failed_or_incomplete')}); print('pending',len(summary['outstanding']),'groups',len(summary['pending_targets']),'failed',summary['failed_or_incomplete'])
(here/'fresh-passed-tests.txt').write_text('\n'.join(sorted(n for b in batches if b['origin']=='v3d.95' for n in b['passed']))+'\n')
(here/'not-qualified-tests.txt').write_text('\n'.join(sorted(summary['outstanding']+summary['failed_or_incomplete']))+'\n')
