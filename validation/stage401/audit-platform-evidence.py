#!/usr/bin/env python3
"""Audit returned v3d.101 Windows evidence, not a substitute for execution or attestation."""
import argparse, hashlib, json, re, sys, zipfile
from pathlib import Path
import xml.etree.ElementTree as ET
ROOT = Path(__file__).resolve().parents[2]
FROZEN = ROOT/'validation/stage401'
VERSION = '0.35.8d.4d.2g.3d.101'
NATIVE_LOGS = ('cmake-version.log','configure.log','native-preflight-build.log','portability-preflight-build.log','build.log','native-ctest.log','native-consumer.log','foundation-acceptance.log')
UNITY_LOGS = ('unity-create.log','unity-build.log','unity-runtime.log')
NATIVE_MARKERS = ('ALL_NATIVE_EXPORTS_PASS 231','NATIVE_ABI_SMOKE_PASS feature=173 abi=1 x64','CONTINUOUS_SIMULATION_PASS 10000 ticks','RETAINED_REPLAY_PASS 296/296')
UNITY_MARKERS = ('MANAGED_LAYOUT_PASS 39 structures 274 fields','UNITY_LIFECYCLE_PASS','MANAGED_GUARD_SNAPSHOT_PASS','MANAGED_ROUTE_HISTORY_PASS','MANAGED_STRUCTURAL_THERMAL_PASS','MANAGED_STRUCTURAL_PHASES_PASS','MANAGED_STRUCTURAL_MAGMA_PASS','MANAGED_STRUCTURAL_STRENGTH_PASS','MANAGED_ITEM_ENTHALPY_PASS','MANAGED_BASALT_RECOVERY_PASS','MANAGED_BASALT_PROVENANCE_PASS','MANAGED_FAIR_THERMAL_EGRESS_PASS','MANAGED_SHARED_THERMAL_EGRESS_PASS','MANAGED_RESUMABLE_THERMAL_EGRESS_PASS','MANAGED_RETAINED_REPLAY_PASS 296/296','MANAGED_SUSTAINED_PASS 20000 ticks','MANAGED_CONTINUOUS_PASS 10000 additional ticks','WINDOWS_MEMORY_SMOKE_PASS samples=11','UNITY_WINDOWS_PLAYER_PASS')
PROOF = {'feature':'173','abi':'1','layouts':'39','fields':'274','fixtures':'296','paired_ticks':'20000','continuous_ticks':'10000','memory_smoke':'PASS','memory_samples':'11', **{k:'PASS' for k in ('coupled_heat','coupled_phases','coupled_magma','coupled_strength','item_enthalpy','basalt_recovery','basalt_provenance','fair_thermal_egress','shared_thermal_egress')}}
ALLOWED = set(NATIVE_LOGS+UNITY_LOGS+('native-ctest.xml','qualification-status.json','process-exits.json','unity-build-pass.txt','unity-runtime-pass.txt','evidence-sha256.json'))
def require(ok,msg):
    if not ok: raise ValueError(msg)
def sha(b): return hashlib.sha256(b).hexdigest()
def decode(b):
    return b.decode('utf-16' if b.startswith((b'\xff\xfe',b'\xfe\xff')) else 'utf-8-sig')
def audit(path):
    manifest_bytes=(FROZEN/'freeze-manifest.json').read_bytes(); registry_bytes=(FROZEN/'registry.json').read_bytes()
    manifest=json.loads(manifest_bytes); registry=json.loads(registry_bytes)
    require(sha(registry_bytes)==manifest['registry_sha256'],'Local registry mismatch')
    expected={n for group in registry.values() for n in group}; require(len(expected)==390,'Local registry count mismatch')
    fixtures={p.removeprefix('validation/') for p in manifest['inputs'] if p.endswith('.initial')}; require(len(fixtures)==296,'Local fixture count mismatch')
    with zipfile.ZipFile(path) as z:
        entries=z.namelist(); require(len(entries)==len(set(entries)) and set(entries)<=ALLOWED,'Unexpected or duplicate evidence filenames')
        require(sum(i.file_size for i in z.infolist())<=128*1024*1024,'Evidence exceeds 128 MiB audit limit')
        require(z.testzip() is None,'Bad ZIP CRC'); files={n:z.read(n) for n in entries}
    def obj(name): return json.loads(decode(files[name]))
    def txt(name): return decode(files[name])
    def markers(name, ms):
        t=txt(name); require(all(m in t for m in ms),f'Missing markers in {name}'); return t
    index=obj('evidence-sha256.json'); require(index['version']==VERSION,'Evidence index version mismatch')
    require(set(index['files'])==set(files)-{'evidence-sha256.json'},'Evidence index coverage mismatch')
    for name,digest in index['files'].items(): require(sha(files[name])==digest.lower(),f'Evidence hash mismatch: {name}')
    s=obj('qualification-status.json'); require(s['version']==VERSION and s['feature']==173 and s['abi']==1,'Status version/feature/ABI mismatch')
    require(s['status'] in ('WINDOWS_NATIVE_PASS_UNITY_NOT_RUN','WINDOWS_UNITY_PLATFORM_PASS') and not s['failure'],'Platform execution incomplete or failed: '+str(s['status']))
    full=s['status']=='WINDOWS_UNITY_PLATFORM_PASS'; require(type(s['nativeOnly']) is bool and s['nativeOnly']==(not full),'Native-only flag inconsistent')
    require(s['manifestSha256']==sha(manifest_bytes) and s['registrySha256']==sha(registry_bytes) and s['sourceSha256']==manifest['inputs']['src/engine.cpp'],'Frozen source/manifest/registry mismatch')
    require(all(s[k]=='PASS' for k in ('frozenInputsBefore','frozenInputsAfter','nativeBuild','ctest','nativeAbiAndReplay','foundationRecovery')),'Native gates incomplete')
    require(re.fullmatch(r'[0-9a-fA-F]{64}',s['dllSha256'] or '') is not None,'Missing native DLL hash')
    receipts=obj('process-exits.json'); names=[r['log'] for r in receipts]; require(len(names)==len(set(names)) and set(names)==set(NATIVE_LOGS+(UNITY_LOGS if full else ())) and all(type(r['exitCode']) is int and r['exitCode']==0 for r in receipts),'Process receipts incomplete or nonzero')
    require(all(files[n].strip() for n in names),'Missing or empty execution log')
    cases=ET.fromstring(files['native-ctest.xml']).findall('.//testcase'); actual=[c.get('name') for c in cases]
    require(len(actual)==390 and len(set(actual))==390 and set(actual)==expected,'CTest inventory mismatch')
    require(all(c.get('status')=='run' and all(c.find(k) is None for k in ('failure','error','skipped')) for c in cases),'CTest nonpassing case')
    native=markers('native-consumer.log',NATIVE_MARKERS); native_paths=re.findall(r'^PASS (.+\.initial)\s*$',native,re.M)
    require(len(native_paths)==296 and set(native_paths)==fixtures,'Native replay path inventory mismatch')
    markers('foundation-acceptance.log',('FOUNDATION_DEPENDENT_RESCUE_PASS',))
    result={'version':VERSION,'native_ctest_passed':390,'native_replay_passed':296,'windows_native':'PASS_RECORDED','unity':'NOT_RUN','memory_smoke':'NOT_RUN','total_rollback_memory':'OPEN','series_closed':False,'evidence_integrity':'PASS','note':'Consistency audit of returned records; not independent execution or cryptographic attestation.'}
    if not full:
        require(all(s[k]=='NOT_RUN' for k in ('unityPlayerBuild','unityPlayerRuntime','memorySmoke')) and not s['playerDllSha256'],'Native-only status contains Unity claims')
        require(not set(files)&set(UNITY_LOGS+('unity-build-pass.txt','unity-runtime-pass.txt')),'Native-only bundle contains Unity artifacts')
        return result
    require(all(s[k]=='PASS' for k in ('unityPlayerBuild','unityPlayerRuntime','memorySmoke')),'Unity gates incomplete')
    require(s['playerDllSha256'].lower()==s['dllSha256'].lower(),'DLL hash mismatch')
    markers('unity-build-pass.txt',('UNITY_WINDOWS_PLAYER_BUILD_PASS','Backend=Mono','Unity='))
    runtime=markers('unity-runtime.log',UNITY_MARKERS)
    paths=re.findall(r'^MANAGED_FIXTURE_PASS (.+\.initial)\s*$',runtime,re.M)
    normalized=[p.replace('\\','/').rsplit('/validation/',1)[-1] for p in paths]
    require(len(normalized)==296 and set(normalized)==fixtures,'Managed replay path inventory mismatch')
    proof=txt('unity-runtime-pass.txt').splitlines(); require(proof and proof[0]=='UNITY_WINDOWS_PLAYER_PASS','Unity proof missing')
    fields=[line.split('=',1) for line in proof[1:] if '=' in line]; require(len(dict(fields))==len(fields) and all(dict(fields).get(k)==v for k,v in PROOF.items()),'Unity proof fields incomplete or conflicting')
    samples=[tuple(map(int,m)) for m in re.findall(r'^WINDOWS_MEMORY_SAMPLE cycle=(\d+) privateBytes=(\d+) workingSetBytes=(\d+)\s*$',runtime,re.M)]
    require([m[0] for m in samples]==list(range(10,101,10))+[101] and all(m[1]>0 and m[2]>0 for m in samples),'Memory sample inventory invalid')
    growth=max(m[1] for m in samples)-samples[0][1]; require(growth<=64*1024**2,'Windows memory smoke budget exceeded')
    result.update(unity='PASS_RECORDED',managed_replay_passed=296,memory_smoke='PASS_RECORDED',private_memory_growth_bytes=growth)
    return result
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__); p.add_argument('bundle',type=Path); args=p.parse_args()
    try: print(json.dumps(audit(args.bundle),indent=2))
    except (OSError,ValueError,KeyError,TypeError,AttributeError,zipfile.BadZipFile,ET.ParseError) as e:
        print('Platform evidence rejected:',e,file=sys.stderr); sys.exit(1)
