#!/usr/bin/env python3
"""Audit returned v5 Windows evidence with an independently generated public CI reference.
The reference must come from trusted Stage540 CI, not from the submitted archive."""
import argparse, hashlib, io, json, re, subprocess, sys, zipfile
from pathlib import Path
import xml.etree.ElementTree as ET
ROOT = Path(__file__).resolve().parents[2]
FROZEN = ROOT/'validation/stage471'
VERSION = '0.35.8d.4d.2g.5.29'
BASE = '09fe5feb4913307c598809eba082b5ec9b221979'
HARNESS = '513b29c018d036d0e9954da3f5044b22c4880adb'
ENGINE = 'e36e0719507901d230910fd3d0e170deced4ac9e'
PORTABILITY = '8ce50e7bf4fd522239dd1a474387adddd96baa66'
PATHS = ('src','include','tests','CMakeLists.txt','Unity','validation/platform','validation/stage373/foundation-rescue-experiment.cpp','validation/stage471/registry.json')
EXTRA = ('Qualify-WindowsUnity-V5.ps1','validation/stage538/FortressV5Smoke.cs')
NATIVE_LOGS = ('cmake-version.log','configure.log','native-preflight-build.log','portability-preflight-build.log','build.log','native-ctest.log','native-consumer.log','foundation-acceptance.log')
UNITY_LOGS = ('unity-create.log','unity-build.log','unity-runtime.log')
NATIVE_MARKERS = ('ALL_NATIVE_EXPORTS_PASS 288','NATIVE_ABI_SMOKE_PASS feature=223 abi=1 x64','ADDITIVE_OVERLOAD_ABI_PASS','CONTINUOUS_SIMULATION_PASS 10000 ticks','RETAINED_REPLAY_PASS 433/433')
UNITY_MARKERS = ('MANAGED_LAYOUT_PASS 39 structures 274 fields','UNITY_LIFECYCLE_PASS','MANAGED_GUARD_SNAPSHOT_PASS','MANAGED_ROUTE_HISTORY_PASS','MANAGED_STRUCTURAL_THERMAL_PASS','MANAGED_STRUCTURAL_PHASES_PASS','MANAGED_STRUCTURAL_MAGMA_PASS','MANAGED_STRUCTURAL_STRENGTH_PASS','MANAGED_ITEM_ENTHALPY_PASS','MANAGED_BASALT_RECOVERY_PASS','MANAGED_BASALT_PROVENANCE_PASS','MANAGED_FAIR_THERMAL_EGRESS_PASS','MANAGED_SHARED_THERMAL_EGRESS_PASS','MANAGED_RESUMABLE_THERMAL_EGRESS_PASS','MANAGED_RETAINED_REPLAY_PASS 433/433','MANAGED_SUSTAINED_PASS 20000 ticks','MANAGED_CONTINUOUS_PASS 10000 additional ticks','WINDOWS_MEMORY_SMOKE_PASS samples=11','MANAGED_V5_OVERLOAD_RECOVERY_PASS roots=2 original_kits=2 cargo=12 stable_ticks=20 envelope=171 journal=207 replay=PASS tick=233','UNITY_WINDOWS_PLAYER_PASS')
PROOF = {'feature':'223','abi':'1','layouts':'39','fields':'274','fixtures':'433','paired_ticks':'20000','continuous_ticks':'10000','memory_smoke':'PASS','memory_samples':'11', **{k:'PASS' for k in ('coupled_heat','coupled_phases','coupled_magma','coupled_strength','item_enthalpy','basalt_recovery','basalt_provenance','fair_thermal_egress','shared_thermal_egress')}}
ALLOWED = set(NATIVE_LOGS+UNITY_LOGS+('native-ctest.xml','qualification-status.json','current-input-sha256.json','process-exits.json','unity-build-pass.txt','unity-runtime-pass.txt','evidence-sha256.json'))
def require(ok,msg):
    if not ok: raise ValueError(msg)
def sha(b): return hashlib.sha256(b).hexdigest()
def decode(b):
    return b.decode('utf-16' if b.startswith((b'\xff\xfe',b'\xfe\xff')) else 'utf-8-sig')
def json_unique(raw):
    def pairs(items):
        out={}
        for k,v in items:
            require(k not in out,'Duplicate JSON member: '+k)
            out[k]=v
        return out
    return json.loads(decode(raw),object_pairs_hook=pairs)
CANDIDATE = '51bb3c60a4765a60ef78693e8075cdbce71504fd'
def audit(path,reference,allow_preflight=False):
    ref=json_unique(Path(reference).read_bytes())
    require((ref['version'],ref['baseline'],ref['harness'],ref['candidate'],ref['source_blob'],ref['portability_blob'])==(VERSION,BASE,HARNESS,CANDIDATE,ENGINE,PORTABILITY),'Reference identity mismatch')
    blobs=ref['blobs']; accepted=ref['hashes']; fixtures=set(ref['fixtures']); expected=set(ref['tests'])
    require(len(blobs)==1560 and set(blobs)==set(accepted) and len(fixtures)==len(ref['fixtures'])==433 and len(expected)==len(ref['tests'])==589,'Reference inventory mismatch')
    require(blobs['src/engine.cpp']==ENGINE and blobs['tests/physical_bridge_atomic.cpp']==PORTABILITY,'Reference source blob mismatch')
    require(fixtures=={p.removeprefix('validation/') for p in blobs if p.endswith('.initial')},'Reference fixture inventory mismatch')
    require(all(isinstance(v,list) and 1<=len(v)<=2 and len(set(v))==len(v) and all(re.fullmatch(r'[0-9a-f]{64}',h) for h in v) for v in accepted.values()),'Reference hashes malformed')
    with zipfile.ZipFile(path) as z:
        entries=z.namelist(); require(len(entries)==len(set(entries)) and set(entries)<=ALLOWED,'Unexpected or duplicate evidence filenames')
        require(sum(i.file_size for i in z.infolist())<=128*1024*1024,'Evidence exceeds 128 MiB audit limit')
        require(z.testzip() is None,'Bad ZIP CRC'); files={n:z.read(n) for n in entries}
    def obj(name): return json_unique(files[name])
    def txt(name): return decode(files[name])
    def markers(name, ms):
        t=txt(name); require(all(m in t for m in ms),f'Missing markers in {name}'); return t
    index=obj('evidence-sha256.json'); require(index['version']==VERSION,'Evidence index version mismatch')
    require(set(index['files'])==set(files)-{'evidence-sha256.json'},'Evidence index coverage mismatch')
    for name,digest in index['files'].items(): require(sha(files[name])==digest.lower(),f'Evidence hash mismatch: {name}')
    s=obj('qualification-status.json')
    require(s['version']==VERSION and s['feature']==223 and s['abi']==1,'Status version/feature/ABI mismatch')
    require(s['candidateEngineBlob']==ENGINE and s['portabilityTestBlob']==PORTABILITY and s['baselineCommit']==BASE,'Candidate identity mismatch')
    head=s['checkoutCommit']
    require(isinstance(head,str) and re.fullmatch(r'[0-9a-f]{40}',head),'Checkout identity malformed')
    require(head==CANDIDATE or (allow_preflight and head==HARNESS),'Checkout not independently bound by this offline reference')
    manifest=obj('current-input-sha256.json')
    require(set(manifest)==set(blobs),'Input manifest inventory mismatch')
    for name,digest in manifest.items():
        require(isinstance(digest,str) and digest in accepted[name],'Input SHA256 mismatch: '+name)
    require(s['manifestSha256']==sha(files['current-input-sha256.json']) and s['registrySha256']==manifest['validation/stage471/registry.json'] and s['sourceSha256']==manifest['src/engine.cpp'],'Source/manifest/registry mismatch')
    require(s['frozenInputsBefore']==s['frozenInputsAfter']=='PASS' and not s['failure'],'Frozen inputs or execution failed')
    require(type(s['nativeOnly']) is bool and type(s['verifyInputsOnly']) is bool,'Status flags malformed')
    if s['status']=='INPUTS_VERIFIED_UNITY_NOT_RUN':
        require(allow_preflight and s['verifyInputsOnly'] and not s['nativeOnly'],'Input preflight is not platform qualification')
        require(set(files)=={'qualification-status.json','current-input-sha256.json','evidence-sha256.json'},'Unexpected preflight evidence')
        require(all(s[k]=='NOT_RUN' for k in ('nativeBuild','ctest','nativeAbiAndReplay','foundationRecovery','unityPlayerBuild','unityPlayerRuntime','memorySmoke','managedV5')) and not s['dllSha256'] and not s['playerDllSha256'],'Preflight contains execution claims')
        return {'version':VERSION,'checkout':head,'source_blob':ENGINE,'input_count':len(blobs),'evidence_integrity':'PASS','windows_native':'NOT_RUN','unity':'NOT_RUN','series_closed':False,'note':'Input verification only; no execution attestation.'}
    require(not s['verifyInputsOnly'] and s['status'] in ('WINDOWS_NATIVE_PASS_UNITY_NOT_RUN','WINDOWS_UNITY_PLATFORM_PASS'),'Platform execution incomplete or failed')
    full=s['status']=='WINDOWS_UNITY_PLATFORM_PASS'
    require(s['nativeOnly']==(not full),'Native-only flag inconsistent')
    require(all(s[k]=='PASS' for k in ('frozenInputsBefore','frozenInputsAfter','nativeBuild','ctest','nativeAbiAndReplay','foundationRecovery')),'Native gates incomplete')
    require(re.fullmatch(r'[0-9a-fA-F]{64}',s['dllSha256'] or '') is not None,'Missing native DLL hash')
    receipts=obj('process-exits.json'); names=[r['log'] for r in receipts]; require(len(names)==len(set(names)) and set(names)==set(NATIVE_LOGS+(UNITY_LOGS if full else ())) and all(type(r['exitCode']) is int and r['exitCode']==0 for r in receipts),'Process receipts incomplete or nonzero')
    require(all(files[n].strip() for n in names),'Missing or empty execution log')
    cases=ET.fromstring(files['native-ctest.xml']).findall('.//testcase'); actual=[c.get('name') for c in cases]
    require(len(actual)==589 and len(set(actual))==589 and set(actual)==expected,'CTest inventory mismatch')
    require(all(c.get('status')=='run' and all(c.find(k) is None for k in ('failure','error','skipped')) for c in cases),'CTest nonpassing case')
    native=markers('native-consumer.log',NATIVE_MARKERS); native_paths=re.findall(r'^PASS (.+\.initial)\s*$',native,re.M)
    require(len(native_paths)==433 and set(native_paths)==fixtures,'Native replay path inventory mismatch')
    markers('foundation-acceptance.log',('FOUNDATION_DEPENDENT_RESCUE_PASS',))
    result={'version':VERSION,'checkout':head,'source_blob':ENGINE,'input_count':len(blobs),'native_ctest_passed':589,'native_replay_passed':433,'windows_native':'PASS_RECORDED','unity':'NOT_RUN','memory_smoke':'NOT_RUN','total_rollback_memory':'OPEN','series_closed':False,'evidence_integrity':'PASS','note':'Consistency audit of returned records; not independent execution or cryptographic attestation.'}
    if not full:
        require(all(s[k]=='NOT_RUN' for k in ('unityPlayerBuild','unityPlayerRuntime','memorySmoke','managedV5')) and not s['playerDllSha256'],'Native-only status contains Unity claims')
        require(not set(files)&set(UNITY_LOGS+('unity-build-pass.txt','unity-runtime-pass.txt')),'Native-only bundle contains Unity artifacts')
        return result
    require(all(s[k]=='PASS' for k in ('unityPlayerBuild','unityPlayerRuntime','memorySmoke','managedV5')),'Unity gates incomplete')
    require(s['playerDllSha256'].lower()==s['dllSha256'].lower(),'DLL hash mismatch')
    markers('unity-build-pass.txt',('UNITY_WINDOWS_PLAYER_BUILD_PASS','Backend=Mono','Unity='))
    runtime=markers('unity-runtime.log',UNITY_MARKERS)
    paths=re.findall(r'^MANAGED_FIXTURE_PASS (.+\.initial)\s*$',runtime,re.M)
    normalized=[p.replace('\\','/').rsplit('/validation/',1)[-1] for p in paths]
    require(len(normalized)==433 and set(normalized)==fixtures,'Managed replay path inventory mismatch')
    proof=txt('unity-runtime-pass.txt').splitlines(); require(proof and proof[0]=='UNITY_WINDOWS_PLAYER_PASS','Unity proof missing')
    fields=[line.split('=',1) for line in proof[1:] if '=' in line]; require(len(dict(fields))==len(fields) and all(dict(fields).get(k)==v for k,v in PROOF.items()),'Unity proof fields incomplete or conflicting')
    samples=[tuple(map(int,m)) for m in re.findall(r'^WINDOWS_MEMORY_SAMPLE cycle=(\d+) privateBytes=(\d+) workingSetBytes=(\d+)\s*$',runtime,re.M)]
    require([m[0] for m in samples]==list(range(10,101,10))+[101] and all(m[1]>0 and m[2]>0 for m in samples),'Memory sample inventory invalid')
    growth=max(m[1] for m in samples)-samples[0][1]; require(growth<=64*1024**2,'Windows memory smoke budget exceeded')
    result.update(unity='PASS_RECORDED',managed_replay_passed=433,managed_v5_recovery='PASS_RECORDED',memory_smoke='PASS_RECORDED',private_memory_growth_bytes=growth)
    return result
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__); p.add_argument('bundle',type=Path); p.add_argument('reference',type=Path); p.add_argument('--allow-preflight',action='store_true'); args=p.parse_args()
    try: print(json.dumps(audit(args.bundle,args.reference,args.allow_preflight),indent=2))
    except (OSError,ValueError,KeyError,TypeError,AttributeError,zipfile.BadZipFile,ET.ParseError,subprocess.CalledProcessError) as e:
        print('Platform evidence rejected:',e,file=sys.stderr); sys.exit(1)
