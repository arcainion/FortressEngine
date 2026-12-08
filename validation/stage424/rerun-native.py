import subprocess, json, os, concurrent.futures, pathlib, sys
root=pathlib.Path(__file__).resolve().parents[2]; stage=root/'validation/stage424'; builds=[pathlib.Path('/mnt/data')/x for x in ['build48','build49','build410','build411','build412','build413','build414','build415','build416','build417','build418','build419']]; alltests={}
for b in builds:
 for t in json.loads(subprocess.check_output(['ctest','--test-dir',str(b),'--show-only=json-v1']))['tests']:
  if t.get('command') and pathlib.Path(t['command'][0]).is_file():alltests[t['name']]=t['command']
wanted=set((root/'validation/stage423/fresh-passed-tests.txt').read_text().splitlines()); wanted.update(['physical_bridge_survivable_material_nutrition_tests','physical_bridge_survivable_cap_exchange_tests','physical_bridge_survivable_reconstruction_tests','physical_bridge_survivable_single_worker_tests'])
env=os.environ.copy();env['LD_LIBRARY_PATH']=str(builds[-1]);
def run(name):
 cmd=alltests.get(name)
 if not cmd:return name,'NOT_RUN','Missing executable'
 if 'atomic' in name and str(builds[-1]) not in cmd[0]:return name,'NOT_RUN','Static implementation not rebuilt'
 try:
  r=subprocess.run(cmd,cwd=pathlib.Path(cmd[0]).parent,env=env,capture_output=True,text=True,timeout=30)
  return name,'PASS' if r.returncode==0 else 'FAIL',r.stdout+r.stderr
 except subprocess.TimeoutExpired:return name,'TIMEOUT','30 second limit'
with concurrent.futures.ThreadPoolExecutor(max_workers=4) as p:
 with (stage/'native-rerun.log').open('w') as log:
  results=[]
  for n,s,out in p.map(run,sorted(wanted)):
   results.append((n,s));log.write(f'{s} {n}\n{out}\n');log.flush();print(s,n,flush=True)
(stage/'native-rerun-results.json').write_text(json.dumps(dict(results),indent=2)+'\n')
