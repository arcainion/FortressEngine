#!/usr/bin/env python3
"""Resume Linux qualification on the exact v3d.101 frozen inputs (v3d.102 evidence release).
Build groups in bounded batches, run CTest serially, and only credit complete JUnit inventories.
Stop on failure; retain logs. Existing Windows evidence remains tied to the unchanged stage401 manifest.
"""
import argparse,datetime,json,os,pathlib,re,subprocess,sys,xml.etree.ElementTree as ET
from importlib.machinery import SourceFileLoader
H=pathlib.Path(__file__).resolve().parent;R=H.parents[1];B=H.parent/'stage401'
V=SourceFileLoader('fe_verify',str(H/'verify-current-evidence.py')).load_module()
def write(p,o):
    q=p.with_suffix(p.suffix+'.tmp');q.write_text(json.dumps(o,indent=2)+'\n');os.replace(q,p)
def run(argv,log):
    with log.open('w') as f:
        f.write('COMMAND: '+json.dumps(list(map(str,argv)))+'\n');f.flush()
        return subprocess.run(list(map(str,argv)),cwd=R,stdout=f,stderr=subprocess.STDOUT).returncode
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--build',type=pathlib.Path,default=R/'build-closure-final');p.add_argument('--jobs',type=int,default=2);p.add_argument('--batch-size',type=int,default=4);p.add_argument('--limit-groups',type=int);p.add_argument('--plan',action='store_true');a=p.parse_args()
    if a.jobs<1 or a.batch_size<1 or (a.limit_groups is not None and a.limit_groups<1):p.error('positive job, batch and group counts required')
    status=V.verify();V.require(not status['failed'],'unresolved regression failure: investigate before resuming');outstanding=set(status['outstanding']);reg=V.read(B/'registry.json'); groups=sorted((t for t in reg if outstanding.intersection(reg[t])),key=lambda t:(-len(outstanding.intersection(reg[t])),t));groups=groups[:a.limit_groups] if a.limit_groups else groups
    print(f'{len(outstanding)} outstanding cases; {len(groups)} selected executable groups',flush=True)
    if a.plan:
        for t in groups:print(t,len(outstanding.intersection(reg[t])))
        return 0
    if not groups:return 0
    base=a.build.resolve();folder=H/'resume'/datetime.datetime.now(datetime.timezone.utc).strftime('%Y%m%dT%H%M%S%fZ');folder.mkdir(parents=True,exist_ok=False)
    rc=run(['cmake','-S',R,'-B',base,'-G','Ninja','-DCMAKE_BUILD_TYPE=Release','-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG','-DFE_PLATFORM_QUALIFICATION=ON','-DBUILD_TESTING=ON'],folder/'configure.log');V.require(rc==0,'configure failed')
    generated={}
    for name,exe in re.findall(r'add_test\(\[=\[(.*?)\]=\] "([^"]+)"',(base/'CTestTestfile.cmake').read_text()): generated.setdefault(pathlib.Path(exe).name,[]).append(name)
    V.require(generated==reg,'configured CTest inventory differs from frozen registry')
    rc=run(['cmake','--build',base,'--parallel',a.jobs,'--target','FortressEngine','fortress_platform_probe'],folder/'preflight.log');V.require(rc==0,'preflight build failed')
    library=base/'libFortressEngine.so';record=V.read(H/'evidence-register.json');V.require(V.sha(library)==record['linux_library_sha256'],'Linux library differs: use matching toolchain or separate qualification')
    for start in range(0,len(groups),a.batch_size):
        targets=groups[start:start+a.batch_size];batch=folder/f'batch-{start//a.batch_size+1:03d}';batch.mkdir();names=[n for t in targets for n in reg[t]];write(batch/'expected.json',names)
        rc=run(['cmake','--build',base,'--parallel',a.jobs,'--target',*targets],batch/'build.log');(batch/'build.exit').write_text(str(rc)+'\n');V.require(rc==0,'batch build failed: '+str(batch));V.require(V.sha(library)==record['linux_library_sha256'],'library changed during build')
        write(batch/'binaries.json',{t:V.sha(base/t) for t in targets})
        pattern='^('+'|'.join(map(re.escape,names))+')$';rc=run(['ctest','--test-dir',base,'--parallel','1','--output-on-failure','--no-tests=error','-R',pattern,'--output-junit',batch/'ctest.xml'],batch/'ctest.log');(batch/'ctest.exit').write_text(str(rc)+'\n')
        cases=ET.parse(batch/'ctest.xml').findall('.//testcase');actual=[c.get('name') for c in cases];V.require(len(actual)==len(set(actual)) and set(actual)==set(names),'incomplete batch: no qualification credit')
        # Recheck frozen inputs after each run, including tests and fixtures.
        subprocess.run([sys.executable,str(B/'verify-frozen-evidence.py')],cwd=R,check=True,stdout=subprocess.DEVNULL)
        for f in [folder/'configure.log',folder/'preflight.log',*batch.iterdir()]:record['files'][f.relative_to(H).as_posix()]=V.sha(f)
        record['reports'].append({'xml':(batch/'ctest.xml').relative_to(H).as_posix(),'exit':(batch/'ctest.exit').relative_to(H).as_posix(),'expected':names});write(H/'evidence-register.json',record)
        result=V.verify();write(H/'verified-linux-evidence.json',result);print(f"{result['combined_passed']}/390 combined; {len(result['outstanding'])} outstanding; {len(result['failed'])} failed",flush=True)
        if rc!=0:return rc
    return 0
if __name__=='__main__':
    try:sys.exit(main())
    except (RuntimeError,OSError,ValueError,KeyError,ET.ParseError,subprocess.CalledProcessError) as e: print(e,file=sys.stderr);sys.exit(1)
