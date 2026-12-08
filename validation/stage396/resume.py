import subprocess,pathlib,json,re,xml.etree.ElementTree as ET, concurrent.futures
root=pathlib.Path('/tmp/fe94/FortressEngine'); build=pathlib.Path('/tmp/fe94-build'); out=pathlib.Path('/tmp/fe96-run'); groups=json.load(open('/tmp/fe94/FortressEngine/validation/stage395/registry.json')); pending=set(json.load(open("/tmp/fe96-pre.json"))["outstanding"]); targets=(out/'targets').read_text().splitlines()
def run(cmd,path):
 with path.open('w') as f:
  f.write('COMMAND: '+repr(cmd)+'\n');f.flush(); return subprocess.run(cmd,stdout=f,stderr=subprocess.STDOUT,cwd=root).returncode
def test(wave,i):
 d=out/f'wave-{i:02}'; d.mkdir(exist_ok=True); expected=[n for t in wave for n in groups[t] if n in pending]; pattern='^('+'|'.join(re.escape(n) for n in expected)+')$'; rc=run(['ctest','--test-dir',str(build),'--output-on-failure','--no-tests=error','--timeout','900','--parallel','2','-R',pattern,'--output-junit',str(d/'ctest.xml')],d/'ctest.log'); cases=ET.parse(d/'ctest.xml').findall('.//testcase') if (d/'ctest.xml').exists() else []; passed=[c.get('name') for c in cases if c.get('status')=='run' and all(c.find(k) is None for k in ('failure','error','skipped'))]; result={'targets':wave,'returncode':rc,'passed':passed,'expected':expected}; (d/'result.json').write_text(json.dumps(result,indent=2)); print('TEST',i,rc,len(passed),len(expected),flush=True)
with concurrent.futures.ThreadPoolExecutor(max_workers=1) as pool:
 futures=[]
 for i in range(24,len(targets),8):
  wave=targets[i:i+8]
  rc=run(['cmake','--build',str(build),'--parallel','3','--target',*wave],out/f'build-wave-{i//8:02}.log')
  print('BUILD',i//8,rc,wave,flush=True)
  if rc!=0: break
  futures.append(pool.submit(test,wave,i//8))
 for f in futures: f.result()
