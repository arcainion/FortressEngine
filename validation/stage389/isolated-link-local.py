import pathlib,re,shlex,subprocess,os,json,concurrent.futures,time
b=pathlib.Path('/tmp/fe88/build'); v=pathlib.Path('/tmp/fe88/FortressEngine/validation/stage389'); logs=v/'test-logs'; out=pathlib.Path('/tmp/fe89-linked');out.mkdir(exist_ok=True)
tests=[]
for line in (b/'CTestTestfile.cmake').read_text().splitlines():
 m=re.match(r'add_test\(\[=\[(.*?)\]=\] (.*)\)$',line)
 if m:tests.append((m[1],shlex.split(m[2])))
# avoid overlap with initial selection, whose list is predetermined
old=pathlib.Path('/tmp/fe87/build'); cm=(v.parents[1]/'CMakeLists.txt').read_text(); linked=set(re.findall(r'target_link_libraries\((\S+)\s+PRIVATE FortressEngine\)',cm)); env=dict(os.environ,LD_LIBRARY_PATH=str(b)); preexisting=set('structural_basalt_provenance_tests structural_closure_disaster_tests structural_closure_integrated_tests structural_phase_atomic_tests structural_thermal_egress_tests structural_thermal_safety_tests structural_thermal_scale_tests'.split());
# link fully compiled object files via generated link command, but use isolated output path.
ready=[]; done=set(); buildlog=(v/'full-build.log').read_text()
for name,cmd in tests:
 target=pathlib.Path(cmd[0]).name
 if target in preexisting or (target in linked and (old/target).is_file()):continue
 if target not in done:
  done.add(target); obj=list((b/'CMakeFiles'/f'{target}.dir').rglob('*.o'))
  if not obj or any(f'{target}.dir/' not in buildlog or not re.search(r'Building CXX object '+re.escape(str(o.relative_to(b)))+r'\s',buildlog+'\n') for o in obj):continue
  command=subprocess.check_output(['ninja','-t','commands',target],cwd=b,text=True).splitlines()[-1]
  command=command.replace(f'-o {target} ',f'-o {out/target} ').replace(f'-Wl,--dependency-file=CMakeFiles/{target}.dir/link.d ', '')
  r=subprocess.run(command,shell=True,cwd=b,capture_output=True,text=True)
  if r.returncode:print('link failure',target,r.stderr,flush=True)
 if (out/target).is_file() and not (logs/(name+'.json')).exists():ready.append((name,[str(out/target)]+cmd[1:]))
print('additional ready',len(ready),flush=True)
def run(t):
 name,cmd=t;start=time.monotonic();log=logs/(name+'.log');rc=None
 try:
  with log.open('w') as f:r=subprocess.run(cmd,env=env,cwd=out,stdout=f,stderr=subprocess.STDOUT,timeout=150);rc=r.returncode;status='PASS' if rc==0 else 'FAIL'
 except subprocess.TimeoutExpired:status='TIMEOUT'
 except OSError as e:status='ERROR';log.write_text(str(e))
 row=dict(name=name,status=status,returncode=rc,seconds=round(time.monotonic()-start,3),kind='fresh-compiled-object-isolated-link',command=cmd);(logs/(name+'.json')).write_text(json.dumps(row));return row
with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:
 for f in concurrent.futures.as_completed([pool.submit(run,t) for t in ready]): print(json.dumps(f.result()),flush=True)
