#!/usr/bin/env python3
"""Audit the supplied v3d.72a text evidence. No claim to binary provenance."""
import argparse, hashlib, json, re, sys
from pathlib import Path

def require(ok, msg):
    if not ok:
        raise ValueError(msg)

def read(path):
    b=path.read_bytes()
    return b.decode('utf-16' if b.startswith((b'\xff\xfe',b'\xfe\xff')) else 'utf-8-sig')

def memory_evidence(text):
    samples=[tuple(map(int,m)) for m in re.findall(r'^WINDOWS_MEMORY_SAMPLE cycle=(\d+) privateBytes=(\d+) workingSetBytes=(\d+)\s*$',text,re.M)]
    if not samples:
        return {'status':'NOT_QUALIFIED','reason':'No new Win32 samples; old zero readings are unusable.'}
    require([s[0] for s in samples]==list(range(10,101,10))+[101],'wrong sample sequence')
    require(all(s[1]>0 and s[2]>0 for s in samples),'zero memory reading')
    base=samples[0][1]; peak=max(s[1] for s in samples); final=samples[-1][1]; limit=64*1024**2
    require(peak-base<=limit,'private-memory smoke ceiling exceeded')
    marker=f'WINDOWS_MEMORY_SMOKE_PASS samples=11 baselinePrivateBytes={base} peakPrivateBytes={peak} finalPrivateBytes={final} growthBytes={peak-base} limitBytes={limit}'
    require(marker in text,'memory summary marker missing or inconsistent')
    return {'status':'PASS','samples':samples,'growth_bytes':peak-base,'limit_bytes':limit}

def audit(logdir, root):
    files=['cmake-version.log','configure.log','portability-preflight-build.log','build(1).log','native-ctest.log','native-consumer.log','unity-create.log','unity-build.log','unity-runtime.log']
    raw={name:read(logdir/name) for name in files}
    configure=raw['configure.log']; build=raw['build(1).log']; pre=raw['portability-preflight-build.log']; tests=raw['native-ctest.log']; native=raw['native-consumer.log']; unity=raw['unity-runtime.log']; ub=raw['unity-build.log']; uc=raw['unity-create.log']
    run=re.search(r'qualification-win[/\\]([^/\\\s]+)',configure).group(1)
    require(all(run in raw[n] for n in files if n!='cmake-version.log'),'run ID mismatch')
    require('Configuring done' in configure and 'Generating done' in configure,'configure not complete')
    for t in [build,pre]:
        require(not re.search(r'\berror (?:C|LNK|MSB)\d+',t),'compiler/linker error')
    linked=re.findall(r'^\s*(\S+\.vcxproj) -> .*?\.exe\s*$',build,re.M)
    prelinked=re.findall(r'^\s*(\S+\.vcxproj) -> .*?\.exe\s*$',pre,re.M)
    require('FortressEngine.vcxproj ->' in build and len(set(linked))==187 and len(set(prelinked))==6,'link inventory')
    passed=re.findall(r'^\s*(\d+)/307 Test\s+#\s*(\d+):\s+(\S+)\s+\.+\s+Passed\s+([0-9.]+) sec',tests,re.M)
    require(len(passed)==307 and {int(t[0]) for t in passed}==set(range(1,308)) and {int(t[1]) for t in passed}==set(range(1,308)) and len({t[2] for t in passed})==307,'incomplete CTest inventory')
    require('100% tests passed, 0 tests failed out of 307' in tests,'CTest summary')
    old=json.loads((root/'stage371-registered.json').read_text())
    # The historical register can be a CTest JSON document or a plain list.
    if isinstance(old,dict) and 'tests' in old:
        names={t['name'] for t in old['tests']}
        require({t[2] for t in passed}==names,'CTest names differ from frozen inventory')
    fixture_names={p.relative_to(root).as_posix() for p in root.rglob('*.initial')}
    npaths=re.findall(r'^PASS (\S+\.initial)\s*$',native,re.M)
    upaths=[x.replace('\\','/').split('/validation/',1)[-1] for x in re.findall(r'^MANAGED_FIXTURE_PASS (.*?\.initial)\s*$',unity,re.M)]
    require(len(fixture_names)==237 and len(npaths)==len(upaths)==237 and set(npaths)==set(upaths)==fixture_names,'fixture inventory mismatch')
    for marker in ['ALL_NATIVE_EXPORTS_PASS 213','CONTINUOUS_SIMULATION_PASS 10000 ticks','NATIVE_ABI_SMOKE_PASS feature=157 abi=1 x64','RETAINED_REPLAY_PASS 237/237']:
        require(marker in native,'missing native '+marker)
    for marker in ['MANAGED_LAYOUT_PASS 39 structures 274 fields','UNITY_LIFECYCLE_PASS','MANAGED_GUARD_SNAPSHOT_PASS','MANAGED_ROUTE_HISTORY_PASS','MANAGED_RETAINED_REPLAY_PASS 237/237','MANAGED_SUSTAINED_PASS 20000 ticks','MANAGED_CONTINUOUS_PASS 10000 additional ticks','UNITY_WINDOWS_PLAYER_PASS']:
        require(marker in unity,'missing managed '+marker)
    require('UNITY_WINDOWS_PLAYER_BUILD_PASS' in ub and 'Application will exit with return code 0' in ub and 'Application will exit with return code 0' in uc,'Unity editor proof')
    require('Exception:' not in unity and 'DllNotFoundException' not in unity,'runtime exception')
    return {'source_release':'0.35.8d.4d.2g.3d.72a','run':run,'evidence_type':'USER_SUPPLIED_TEXT_LOGS','native_build':'PASS_LOG_EVIDENCE','linked_executables':len(set(linked)), 'preflight_targets':len(set(prelinked)), 'ctest_pass':len(passed),'ctest_seconds_sum':round(sum(float(t[3]) for t in passed),2),'ctest_wall_seconds':float(re.search(r'Total Test time \(real\) = ([\d.]+)',tests).group(1)), 'native_exports':213,'native_replay':len(npaths),'managed_replay':len(upaths),'managed_layouts':39,'managed_fields':274,'unity_build':'PASS_LOG_EVIDENCE','unity_runtime':'PASS_LOG_EVIDENCE','memory':memory_evidence(unity),'aggregate_status_json':'NOT_SUPPLIED','dll_hash_identity':'NOT_INDEPENDENTLY_VERIFIED','logs_sha256':{name:hashlib.sha256((logdir/name).read_bytes()).hexdigest() for name in files}}

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('logs',type=Path);p.add_argument('--validation-root',type=Path,default=Path(__file__).resolve().parents[1]);a=p.parse_args()
    print(json.dumps(audit(a.logs,a.validation_root),indent=2))
