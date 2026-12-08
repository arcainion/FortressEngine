#!/usr/bin/env python3
"""Build and execute registered Linux CTest groups incrementally; fail closed.

Each group is one CMake executable target. Results can be resumed only when
source inputs, compiler configuration, test executable, library and registered
commands match. Logs and JUnit files are kept for every group. A selected run
never asserts complete suite qualification. No production code is modified.
"""
import argparse, hashlib, json, os, re, subprocess, sys, xml.etree.ElementTree as ET
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
EXPECTED = 390

def digest(paths):
    h = hashlib.sha256()
    for p in sorted(set(paths)):
        h.update(str(p).encode() + b'\0')
        with p.open('rb') as f:
            for chunk in iter(lambda: f.read(1024 * 1024), b''):
                h.update(chunk)
        h.update(b'\0')
    return h.hexdigest()

def write_json(path, obj):
    tmp = path.with_suffix(path.suffix + '.tmp')
    tmp.write_text(json.dumps(obj, indent=2) + '\n'); os.replace(tmp, path)

def run(argv, log, cwd=ROOT):
    with log.open('w') as out:
        out.write('COMMAND: ' + json.dumps([str(a) for a in argv]) + '\n'); out.flush()
        return subprocess.run([str(a) for a in argv], cwd=cwd, stdout=out, stderr=subprocess.STDOUT).returncode

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--build', type=Path, default=ROOT/'build-closure-batches')
    p.add_argument('--evidence', type=Path, default=ROOT/'qualification-batches')
    p.add_argument('--jobs', type=int, default=2)
    p.add_argument('--target', action='append', help='Select a registered executable group; repeat if needed')
    p.add_argument('--plan', action='store_true')
    p.add_argument('--rerun', action='store_true')
    args=p.parse_args(); build=args.build.resolve(); evidence=args.evidence.resolve()
    if args.jobs<1: p.error('--jobs must be positive')
    evidence.mkdir(parents=True, exist_ok=True)
    if run(['cmake','-S',ROOT,'-B',build,'-G','Ninja','-DCMAKE_BUILD_TYPE=Release','-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG','-DFE_PLATFORM_QUALIFICATION=ON','-DBUILD_TESTING=ON'],evidence/'configure.log'):
        return 1
    # Single-config Ninja CMake generated add_test statements, including
    # unbuilt executables (ctest JSON omits commands for those targets).
    registry=(build/'CTestTestfile.cmake').read_text()
    groups=defaultdict(list)
    for name, exe in re.findall(r'add_test\(\[=\[(.*?)\]=\] "([^"]+)"',registry):
        path=Path(exe)
        if path.parent!=build: raise RuntimeError('Unsupported CTest command: '+exe)
        groups[path.name].append(name)
    names=[n for v in groups.values() for n in v]
    if len(names)!=EXPECTED or len(set(names))!=EXPECTED: raise RuntimeError('Unexpected CTest registry size')
    write_json(evidence/'registry.json',dict(groups))
    selected=args.target or list(groups)
    if len(set(selected))!=len(selected) or any(t not in groups for t in selected): p.error('Unknown or duplicate target')
    if args.plan:
        print(f'{len(names)} tests in {len(groups)} groups; {len(selected)} selected groups'); return 0
    # A full content manifest also includes fixture inputs, not just engine.cpp.
    files=[ROOT/'CMakeLists.txt',Path(__file__).resolve(),build/'CMakeCache.txt']
    for directory in ('src','include','tests','validation/platform'):
        files.extend(f for f in (ROOT/directory).rglob('*') if f.is_file())
    files.extend(f for f in (ROOT/'validation').rglob('*') if f.is_file() and f.suffix in ('.initial','.expected','.journal'))
    files.extend((build/'CMakeFiles').glob('*/CMakeCXXCompiler.cmake'))
    key=digest(files)
    if run(['cmake','--build',build,'--parallel',str(args.jobs),'--target','FortressEngine','fortress_platform_probe'],evidence/'preflight-build.log'):
        return 1
    library=build/'libFortressEngine.so'; libkey=digest([library]); results={}
    for target in selected:
        folder=evidence/target; folder.mkdir(exist_ok=True)
        resultpath=folder/'result.json'; executable=build/target
        if run(['cmake','--build',build,'--parallel',str(args.jobs),'--target',target],folder/'build.log'):
            result={'status':'BUILD_FAILED','tests':groups[target]}; write_json(resultpath,result);results[target]=result;continue
        binarykey=digest([executable]); testnames=groups[target]
        stamp={'input_digest':key,'library_digest':libkey,'binary_digest':binarykey,'tests':testnames}
        old=json.loads(resultpath.read_text()) if resultpath.exists() else {}
        junit=folder/'ctest.xml'
        if not args.rerun and old.get('status')=='PASS' and old.get('stamp')==stamp and junit.exists() and old.get('junit_digest')==digest([junit]):
            results[target]=old; print('RESUME PASS',target,flush=True);continue
        pattern='^('+'|'.join(re.escape(n) for n in testnames)+')$'
        junit.unlink(missing_ok=True)
        rc=run(['ctest','--test-dir',build,'--output-on-failure','--no-tests=error','--timeout','900','--parallel',str(args.jobs),'-R',pattern,'--output-junit',junit],folder/'ctest.log')
        cases=[]
        if junit.exists(): cases=ET.parse(junit).findall('.//testcase')
        passed=[c.get('name') for c in cases if c.find('failure') is None and c.find('error') is None and c.find('skipped') is None and c.get('status')=='run']
        ok=rc==0 and len(cases)==len(testnames) and sorted(passed)==sorted(testnames)
        result={'status':'PASS' if ok else 'TEST_FAILED_OR_INCOMPLETE','stamp':stamp,'passed':passed,'returncode':rc,'junit_digest':digest([junit]) if junit.exists() else None}
        write_json(resultpath,result);results[target]=result; print(result['status'],target,len(passed),'/',len(testnames),flush=True)
    all_pass=not args.target and len(results)==len(groups) and all(r['status']=='PASS' for r in results.values())
    replay='NOT_RUN'
    if all_pass:
        rc=run([build/'fortress_platform_probe','--fixtures',ROOT/'validation'],evidence/'native-replay.log',cwd=build)
        text=(evidence/'native-replay.log').read_text()
        replay='PASS' if rc==0 and all(m in text for m in ('ALL_NATIVE_EXPORTS_PASS 231','NATIVE_ABI_SMOKE_PASS','CONTINUOUS_SIMULATION_PASS 10000 ticks','RETAINED_REPLAY_PASS 296/296')) else 'FAIL'
    summary={'registered':EXPECTED,'selected_tests':sum(len(groups[t]) for t in selected),'passed_tests':sum(len(r.get('passed',[])) for r in results.values()),'all_native_tests_pass':all_pass,'replay':replay,'linux_native_gate_pass':all_pass and replay=='PASS','windows_unity':'NOT_RUN_BY_THIS_SCRIPT','groups':results}
    write_json(evidence/'summary.json',summary)
    return 0 if (all_pass and replay=='PASS') or (args.target and all(r['status']=='PASS' for r in results.values())) else 1

if __name__=='__main__': sys.exit(main())
