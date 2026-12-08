import pathlib,re,shlex,subprocess,os,json,concurrent.futures,time
b=pathlib.Path('/tmp/fe88/build'); old=pathlib.Path('/tmp/fe87/build'); v=pathlib.Path('/tmp/fe88/FortressEngine/validation/stage389'); out=v/'test-logs';out.mkdir(exist_ok=True)
# CTest commands including unavailable executables (CTest JSON omits them).
tests=[]
for line in (b/'CTestTestfile.cmake').read_text().splitlines():
 m=re.match(r'add_test\(\[=\[(.*?)\]=\] (.*)\)$',line)
 if m:tests.append((m[1],shlex.split(m[2])))
assert len(tests)==374
# All older dynamically linked consumers were already accepted against the baseline.
# Verify their actual source bytes against the v3d.87 archive, and library resolution.
import zipfile
z=zipfile.ZipFile('/mnt/data/FortressEngine-0.35.8d.4d.2g.3d.87.zip')
cm=(v.parents[1]/'CMakeLists.txt').read_text();sources=dict(re.findall(r'add_executable\((\S+)\s+(\S+\.cpp)\)',cm)); linked=set(re.findall(r'target_link_libraries\((\S+)\s+PRIVATE FortressEngine\)',cm));env=dict(os.environ,LD_LIBRARY_PATH=str(b));
ready=[]
for name,cmd in tests:
 target=pathlib.Path(cmd[0]).name
 if pathlib.Path(cmd[0]).is_file():ready.append((name,cmd,'current-build'))
 elif target in linked and (old/target).is_file() and (v.parents[1]/sources[target]).read_bytes()==z.read('FortressEngine/'+sources[target]):
  p=subprocess.run(['ldd',str(old/target)],env=env,capture_output=True,text=True)
  if str(b/'libFortressEngine.so') in p.stdout:ready.append((name,[str(old/target)]+cmd[1:],'retained-dynamic-consumer'))
print('ready',len(ready),flush=True)
def run(t):
 name,cmd,kind=t;start=time.monotonic();log=out/(name+'.log');
 try:
  with log.open('w') as f: r=subprocess.run(cmd,env=env,cwd=b,stdout=f,stderr=subprocess.STDOUT,timeout=120);status='PASS' if r.returncode==0 else 'FAIL';rc=r.returncode
 except subprocess.TimeoutExpired:status='TIMEOUT';rc=None
 except OSError as e:status='ERROR';rc=None;log.write_text(str(e))
 row=dict(name=name,status=status,returncode=rc,seconds=round(time.monotonic()-start,3),kind=kind,command=cmd);(out/(name+'.json')).write_text(json.dumps(row));return row
with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:
 for f in concurrent.futures.as_completed([pool.submit(run,t) for t in ready]): print(json.dumps(f.result()),flush=True)
