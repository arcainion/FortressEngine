#!/usr/bin/env python3
import sys,json,pathlib,subprocess,os,concurrent.futures
root=pathlib.Path(__file__).resolve().parents[2]; stage=root/'validation/stage439';build=pathlib.Path(sys.argv[1]); env=dict(os.environ,LD_LIBRARY_PATH=str(build)); prior=root/'validation/stage438'; wanted=set((prior/'fresh-passed-tests.txt').read_text().splitlines()); commands={}
for s in ['stage436','stage437','stage438']:
 for t in json.loads((root/'validation'/s/'ctest-inventory.json').read_text())['tests']:
  if t.get('command'): commands[t['name']]=t['command']
def run(n):
 c=commands[n]; exe=pathlib.Path(c[0]);fresh=build/exe.name
 if fresh.exists():exe=fresh
 elif not exe.exists() or 'libFortressEngine.so' not in subprocess.run(['ldd',str(exe)],capture_output=True,text=True).stdout:return n,'NOT_RUN','Missing fresh direct test executable'
 c=[str(exe)]+[a.replace('/tmp/fe28/FortressEngine',str(root)) for a in c[1:]]
 try:
  p=subprocess.run(c,cwd=build,env=env,capture_output=True,text=True,timeout=120);return n,'PASS' if p.returncode==0 else 'FAIL',p.stdout+p.stderr
 except subprocess.TimeoutExpired:return n,'TIMEOUT','120 second timeout'
results={}
with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool,(stage/'native-rerun.log').open('w') as log:
 for n,s,text in pool.map(run,sorted(wanted)):
  results[n]=s;log.write(f'{s} {n}\n{text}\n');log.flush();print(s,n,flush=True)
(stage/'native-rerun-results.json').write_text(json.dumps(results,indent=2)+'\n')
