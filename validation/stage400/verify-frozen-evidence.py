#!/usr/bin/env python3
"""Verify v3d.100 test-only delta and retained plus fresh qualification evidence.
This is an integrity/consistency check of recorded executions, not a rerun or
an authentication of the toolchain. Linux evidence cannot qualify Windows.
"""
import argparse, hashlib, json, pathlib, sys, xml.etree.ElementTree as ET
HERE=pathlib.Path(__file__).resolve().parent
ROOT=HERE.parents[1]
OLD=HERE.parent/"stage396"
CHANGED="tests/structural_closure_disaster.cpp"

def sha(path):
    h=hashlib.sha256()
    with path.open('rb') as f:
        for chunk in iter(lambda:f.read(1024*1024),b''): h.update(chunk)
    return h.hexdigest()

def inputs():
    files=[ROOT/'CMakeLists.txt',ROOT/'validation/stage373/foundation-rescue-experiment.cpp']
    for directory in ('src','include','tests','validation/platform','Unity'):
        files.extend(p for p in (ROOT/directory).rglob('*') if p.is_file())
    files.extend(p for p in (ROOT/'validation').rglob('*') if p.is_file() and p.suffix in ('.initial','.expected','.journal'))
    return {p.relative_to(ROOT).as_posix():sha(p) for p in sorted(set(files))}

def require(condition,message):
    if not condition: raise RuntimeError(message)

def verify():
    manifest=json.loads((HERE/'freeze-manifest.json').read_text())
    require(inputs()==manifest['inputs'],'Frozen source/test/fixture inputs differ; do not reuse evidence')
    old_manifest=json.loads((OLD/'freeze-manifest.json').read_text())
    require(sha(OLD/'freeze-manifest.json')=='10761fb8e5d4eb98ea7847c985fe910fcfe633e91058cbf56d6f1eb1340c5a24','Historical manifest differs')
    require(set(manifest['inputs'])==set(old_manifest['inputs']),'Frozen inventory differs')
    require({p for p in manifest['inputs'] if manifest['inputs'][p]!=old_manifest['inputs'][p]}=={CHANGED},'Unexpected frozen input delta')
    baseline=HERE/'structural_closure_disaster.cpp.baseline'
    require(sha(baseline)==old_manifest['inputs'][CHANGED],'Old test source mismatch')
    a=baseline.read_text(); b=(ROOT/CHANGED).read_text()
    require(a.split('// Sweep the two occupancy allocations',1)[0]==b.split('// Sweep all throwing allocation boundaries',1)[0] and a.split('// Measure actual safe arrival',1)[1]==b.split('// Measure actual safe arrival',1)[1],'Change extends beyond intended regression')
    registry=json.loads((HERE/'registry.json').read_text())
    require(sha(HERE/'registry.json')==manifest['registry_sha256'],'Test registry differs')
    names=[n for group in registry.values() for n in group]
    require(len(names)==len(set(names))==390,'Unexpected test registry')
    evidence=json.loads((OLD/'evidence-register.json').read_text())
    require(evidence['input_manifest_sha256']==sha(OLD/'freeze-manifest.json'),'Retained evidence tied to different historical manifest')
    replay=evidence['retained_replay']
    for rel,digest in replay['files'].items(): require(sha(ROOT/rel)==digest,'Replay evidence file differs: '+rel)
    replay_text=(ROOT/replay['report']).read_text()
    require((ROOT/replay['exit']).read_text().strip()=='0' and all(marker in replay_text for marker in ('ALL_NATIVE_EXPORTS_PASS 231','NATIVE_ABI_SMOKE_PASS','CONTINUOUS_SIMULATION_PASS 10000 ticks','RETAINED_REPLAY_PASS 296/296')),'Retained ABI/replay evidence incomplete')
    seen={}; origins={}; failed=set()
    for batch in evidence['batches']:
        for rel,digest in batch['files'].items():
            require(sha(ROOT/rel)==digest,'Evidence file differs: '+rel)
        if batch['kind']=='junit':
            cases=ET.parse(ROOT/batch['report']).findall('.//testcase')
            actual={c.get('name') for c in cases}
            require(len(actual)==len(cases) and actual==set(batch['expected']),'JUnit registry mismatch: '+batch['report'])
            passed={c.get('name') for c in cases if c.get('status')=='run' and all(c.find(k) is None for k in ('failure','error','skipped'))}
            require(passed==set(batch['passed']),'JUnit status mismatch: '+batch['report'])
            if batch['returncode']==0: require(passed==actual,'Successful exit with incomplete test evidence')
            failed.update(actual-passed)
        elif batch['kind']=='direct':
            require(batch['passed']==['structural_closure_repeated_max_profile_tests'] and batch['returncode']==0,'Unexpected direct execution evidence')
            txt=(ROOT/batch['report']).read_text()
            require(all(marker in txt for marker in ('scan samples=100','landing samples=30','actual_burials=30 checkpoint_comparison_first_last=PASS')),'Direct profile incomplete')
            passed=set(batch['passed'])
        else: raise RuntimeError('Unknown batch evidence type')
        for name in passed:
            require(name in names,'Unregistered case: '+name)
            require(name not in seen,'Duplicate passing evidence: '+name)
            seen[name]=batch['report']; origins[name]=batch['origin']
    resolutions=evidence.get('resolved_infrastructure_failures',{})
    require(set(seen)&failed==set(resolutions),'Conflicting evidence requires explicit disposition')
    for name, disposition in resolutions.items():
        require(seen[name]==disposition['retry_report'],'Retry report mismatch')
        first=ET.parse(ROOT/disposition['original_report']).findall('.//testcase')
        original=[c for c in first if c.get('name')==name]
        require(len(original)==1 and original[0].find('failure') is not None and original[0].find('failure').get('message')=='Subprocess killed','Original failure is not the recorded resource interruption')
        for rel,digest in disposition['files'].items(): require(sha(ROOT/rel)==digest,'Infrastructure evidence differs: '+rel)
        require('oom_kill 1' in (ROOT/disposition['memory_events']).read_text(),'OOM evidence missing')
        failed.remove(name)
    require(not (set(seen)&failed),'Conflicting evidence requires explicit disposition')
    require(set(seen)==set(names) and not failed,'Historical qualification incomplete')
    replacement=json.loads((HERE/'replacement-evidence.json').read_text())
    require(replacement['superseded_group']=='structural_closure_disaster_tests','Unexpected replacement group')
    for rel,digest in replacement['files'].items(): require(sha(ROOT/rel)==digest,'Fresh evidence differs: '+rel)
    require(replacement['returncode']==replacement['build_returncode']==0 and (HERE/'ctest.exit').read_text().strip()=='0' and (HERE/'build.exit').read_text().strip()=='0','Fresh test or build failure')
    cases=ET.parse(ROOT/replacement['report']).findall('.//testcase')
    fresh={c.get('name') for c in cases}
    require(len(cases)==len(fresh)==8 and fresh==set(registry[replacement['superseded_group']]),'Fresh test inventory mismatch')
    require(all(c.get('status')=='run' and all(c.find(k) is None for k in ('failure','error','skipped')) for c in cases),'Fresh CTest nonpassing case')
    evac=next(c for c in cases if c.get('name')=='structural_closure_disaster_evac_atomicity_tests')
    require('evacuation and index rebuild exhaustive allocation sweep and successful retry PASS' in (evac.findtext('system-out') or ''),'Corrected regression marker absent')
    summary={'registered':len(names),'passed':len(seen),'fresh':len(fresh),'retained':len(seen)-len(fresh),'failed_or_incomplete':[],'outstanding':[],'pending_targets':[],'native_test_gate_pass':True,'qualification_basis':'8 fresh group cases; 382 retained unaffected cases, exactly one test-only input delta verified; no full fresh suite','retained_replay':'296/296 (v3d.94; not rerun)','replay_and_platform_gates_separate':True}
    return summary

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--targets',action='store_true');args=p.parse_args()
    try: result=verify()
    except (RuntimeError,OSError,ValueError,KeyError,ET.ParseError) as exc:
        print('Evidence verification failed:',exc,file=sys.stderr);return 1
    if args.targets: print('\n'.join(result['pending_targets']))
    else: print(json.dumps(result,indent=2))
    return 0
if __name__=='__main__': sys.exit(main())
