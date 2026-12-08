#!/usr/bin/env python3
"""Build CMake-generated linked test commands without rebuilding frozen engine."""
import argparse, subprocess, hashlib, concurrent.futures, json
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('build',type=Path);p.add_argument('library',type=Path);p.add_argument('targets',type=Path);p.add_argument('evidence',type=Path);p.add_argument('--jobs',type=int,default=3);a=p.parse_args()
b=a.build.resolve(); l=a.library.resolve(); sha=lambda p: hashlib.sha256(p.read_bytes()).hexdigest(); h=sha(l); assert sha(b/'libFortressEngine.so')==h
names=a.targets.read_text().splitlines(); assert len(names)==len(set(names)); a.evidence.mkdir(parents=True,exist_ok=False)
def run(n):
    assert n.isidentifier()
    cmds=subprocess.check_output(['ninja','-t','commands',n],cwd=b,text=True).splitlines(); cmds=[c for c in cmds if f'CMakeFiles/{n}.dir/' in c]; assert len(cmds)==2 and ' -c ' in cmds[0] and ' -o '+n+' ' in cmds[1] and 'libFortressEngine.so' in cmds[1] and '/src/engine.cpp' not in ''.join(cmds)
    with (a.evidence/(n+'.log')).open('w') as out:
        for c in cmds:
            out.write(c+'\n');out.flush()
            try: r=subprocess.run(c,shell=True,cwd=b,stdout=out,stderr=subprocess.STDOUT,timeout=30)
            except subprocess.TimeoutExpired: return {'target':n,'status':'TIMEOUT'}
            if r.returncode:return {'target':n,'status':'FAIL','returncode':r.returncode}
    assert sha(b/'libFortressEngine.so')==h
    return {'target':n,'status':'PASS','exe_sha256':sha(b/n),'library_sha256':h}
with (a.evidence/'results.jsonl').open('w') as out, concurrent.futures.ThreadPoolExecutor(max_workers=a.jobs) as pool:
    results=[]
    for f in concurrent.futures.as_completed([pool.submit(run,n) for n in names]):
        r=f.result();results.append(r);out.write(json.dumps(r)+'\n');out.flush();print(json.dumps(r),flush=True)
raise SystemExit(any(r['status']!='PASS' for r in results))
