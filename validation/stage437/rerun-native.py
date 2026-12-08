#!/usr/bin/env python3
"""Fresh execution against this release library or a freshly built direct test."""
import sys, json, pathlib, subprocess, os, concurrent.futures
root=pathlib.Path(__file__).resolve().parents[2];stage=root/'validation/stage437';build=pathlib.Path(sys.argv[1]);old=pathlib.Path(sys.argv[2]);prior=json.loads((root/'validation/stage436/ctest-inventory.json').read_text())['tests'];wanted=set((root/'validation/stage436/fresh-passed-tests.txt').read_text().splitlines());env=dict(os.environ,LD_LIBRARY_PATH=str(build));out={};jobs=[]
for t in prior:
 n=t['name'];c=t.get('command',[])
 if n not in wanted or not c:continue
 exe=pathlib.Path(c[0]);fresh=build/exe.name
 if fresh.is_file():exe=fresh
 elif exe.is_file() and 'libFortressEngine.so' in subprocess.run(['ldd',str(exe)],capture_output=True,text=True).stdout:pass
 else:continue
 args=[str(x).replace('/tmp/fe28/FortressEngine',str(root)) for x in c[1:]];jobs.append((n,[str(exe)]+args))
def run(t):
 n,c=t
 try:
  p=subprocess.run(c,cwd=build,env=env,capture_output=True,text=True,timeout=75);return n,'PASS' if p.returncode==0 else 'FAIL',p.stdout+p.stderr
 except subprocess.TimeoutExpired:return n,'TIMEOUT','75 second timeout'
with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool,(stage/'native-rerun.log').open('w') as log:
 for n,s,text in pool.map(run,jobs):
  out[n]=s;log.write(f'{s} {n}\n{text}\n');log.flush();print(s,n,flush=True)
(stage/'native-rerun-results.json').write_text(json.dumps(out,indent=2)+'\n')
