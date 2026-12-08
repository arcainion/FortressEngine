#!/usr/bin/env python3
"""Run executable CTest cases against the local cumulative build. Missing binaries are NOT_RUN."""
import sys,json,subprocess,concurrent.futures,pathlib
root=pathlib.Path(__file__).resolve().parents[2]; stage=root/'validation/stage430'; build=pathlib.Path(sys.argv[1]); inv=json.loads(subprocess.check_output(['ctest','--test-dir',str(build),'--show-only=json-v1']))['tests']; wanted=set((root/'validation/stage429/fresh-passed-tests.txt').read_text().splitlines())|{'physical_bridge_deck_frontier_repair_tests','physical_bridge_deck_saturated_reconstruction_tests','structural_stair_support_tests'}
oldpath=stage/'native-rerun-results.json'; results=json.loads(oldpath.read_text()) if oldpath.exists() else {}; tests=[t for t in inv if t['name'] in wanted and results.get(t['name'])!='PASS' and (t.get('command') and pathlib.Path(t['command'][0]).is_file()) and (len(sys.argv)<3 or (sys.argv[2]=='atomic')==('physical_bridge_atomic_tests' in t['command'][0]))]
def run(t):
 try:
  p=subprocess.run(t['command'],cwd=build,capture_output=True,text=True,timeout=60)
  return t['name'],'PASS' if p.returncode==0 else 'FAIL',p.stdout+p.stderr
 except subprocess.TimeoutExpired:return t['name'],'TIMEOUT','60 second timeout'
with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool, (stage/'native-rerun.log').open('a') as log:
 for n,s,out in pool.map(run,tests):
  results[n]=s;log.write(f'{s} {n}\n{out}\n');log.flush();print(s,n,flush=True)
oldpath.write_text(json.dumps(results,indent=2)+'\n')
