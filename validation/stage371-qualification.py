"""Compile and qualify remaining registered targets in bounded groups; retain all logs and JUnit results.
Usage: python validation/stage371-qualification.py /absolute/build/path [batch-size] [build-jobs]
Configure with -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG' first.
Existing stage371-*-results.xml testcases are treated as already executed; failed cases require explicit retry.
"""
import pathlib,sys,subprocess,json,re,shlex,xml.etree.ElementTree as ET,time
root=pathlib.Path(__file__).resolve().parent; build=pathlib.Path(sys.argv[1]).resolve(); size=int(sys.argv[2]) if len(sys.argv)>2 else 8; jobs=int(sys.argv[3]) if len(sys.argv)>3 else 4
rows=[]
for l in (build/'CTestTestfile.cmake').read_text().splitlines():
 m=re.match(r'add_test\(\[=\[(.*?)\]=\] (.*)\)$',l)
 if m: rows.append({'name':m.group(1),'command':shlex.split(m.group(2))})
executed=set()
for f in root.glob('stage371-*-results.xml'):
 for t in ET.parse(f).iter('testcase'):executed.add(t.attrib['name'])
pending=[r for r in rows if r['name'] not in executed]; targets=list(dict.fromkeys(pathlib.Path(r['command'][0]).name for r in pending)); print(f'Registered {len(rows)}; already executed {len(executed)}; remaining {len(pending)} across {len(targets)} targets',flush=True)
for i in range(0,len(targets),size):
 group=targets[i:i+size]; tag=f'stage371-group{i//size+1:02d}'; start=time.monotonic(); names=[r['name'] for r in pending if pathlib.Path(r['command'][0]).name in group]
 print(tag,'build',len(group),'targets',group,flush=True)
 with (root/f'{tag}-build.log').open('w') as f: rc=subprocess.call(['cmake','--build',str(build),'-j'+str(jobs),'--target',*group],stdout=f,stderr=subprocess.STDOUT)
 (root/f'{tag}-build.exit').write_text(str(rc)+'\n'); print(tag,'build rc',rc,'seconds',round(time.monotonic()-start,2),flush=True)
 # If a combined build fails, separately retry each missing target so unrelated tests are not suppressed.
 if rc:
  for t in group:
   if not (build/t).is_file():
    with (root/f'{tag}-{t}-retry.log').open('w') as f: rr=subprocess.call(['cmake','--build',str(build),'-j1','--target',t],stdout=f,stderr=subprocess.STDOUT)
    print(tag,'retry',t,rr,flush=True)
 names=[r['name'] for r in pending if pathlib.Path(r['command'][0]).name in group and pathlib.Path(r['command'][0]).is_file()]
 if not names:continue
 regex='^('+'|'.join(re.escape(n) for n in names)+')$'; (root/f'{tag}.regex').write_text(regex)
 with (root/f'{tag}-tests.log').open('w') as f: rc=subprocess.call(['ctest','--test-dir',str(build),'-R',regex,'-j2','--timeout','180','--output-on-failure','--output-junit',str(root/f'{tag}-results.xml')],stdout=f,stderr=subprocess.STDOUT)
 (root/f'{tag}-tests.exit').write_text(str(rc)+'\n'); print(tag,'tests',len(names),'rc',rc,'elapsed seconds',round(time.monotonic()-start,2),flush=True)
print('Completed all scheduled groups',flush=True)
