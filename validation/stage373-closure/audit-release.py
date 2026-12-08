#!/usr/bin/env python3
"""Independent evidence-only audit; never infers binary provenance from pass markers."""
import argparse, collections, hashlib, json, re, sys
from pathlib import Path
from importlib.util import spec_from_file_location, module_from_spec

HERE = Path(__file__).resolve().parent
VALIDATION = HERE.parent
sys.dont_write_bytecode = True
spec = spec_from_file_location('prior_audit', VALIDATION/'stage373/audit-windows-evidence.py')
prior = module_from_spec(spec); spec.loader.exec_module(prior)
require = prior.require
read = prior.read
FILES = ('cmake-version.log','configure.log','native-preflight-build.log','portability-preflight-build.log','build.log','native-ctest.log','native-consumer.log','foundation-acceptance.log','unity-create.log','unity-build.log','unity-runtime.log','unity-runtime-pass.txt')
PROOF = {'feature':'157','abi':'1','layouts':'39','fields':'274','fixtures':'237','paired_ticks':'20000','continuous_ticks':'10000','memory_smoke':'PASS','memory_samples':'11'}
FOUNDATION = dict(wall=133,bridge=178,recovered=193,health=3550,disabledHealth=3500,retainedUIDs=5,checkpoints=2,replays=2)

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def audit(logs, validation=VALIDATION, status=None, native_dll=None, player_dll=None):
    raw = {f:read(logs/f) for f in FILES}
    def marker(file, value):
        require(value in raw[file], f'{file}: missing {value}')
    run = re.search(r'qualification-win[/\\]([^/\\\s]+)',raw['configure.log']).group(1)
    require(all(run in raw[f] for f in FILES if f not in ('cmake-version.log','foundation-acceptance.log','unity-runtime-pass.txt')),'run ID mismatch')
    for m in ('Configuring done','Generating done','MSVC 19.44'):
        marker('configure.log',m)
    links={}; warnings={}
    for f in ('native-preflight-build.log','portability-preflight-build.log','build.log'):
        s=raw[f]
        require(not re.search(r'\b(?:fatal\s+)?error\s+(?:C|LNK|MSB)\d+',s,re.I),f'{f}: compiler/linker/MSBuild error')
        links[f]=set(re.findall(r'^\s*(\S+)\.vcxproj -> .*?\.exe\s*$',s,re.M))
        primary=[]
        for line in s.splitlines():
            m=re.search(r'warning (C\d+):\s*(.*)$',line)
            if m and not m[2].startswith(('with ','and ','[',']','_Ty')):
                primary.append(m[1])
        warnings[f]=dict(collections.Counter(primary))
    require(len(links['build.log'])==188,'main executable inventory')
    require(links['native-preflight-build.log']=={'fortress_platform_probe'},'native preflight inventory')
    require(links['portability-preflight-build.log']=={'structural_scalable_workshop_tests','structural_construction_scheduling_tests','structural_rescue_ablation_tests','structural_rescue_adaptive_tests','structural_rescue_capacity_tests','structural_rescue_deadline_tests'},'portability preflight inventory')
    for f in ('native-preflight-build.log','build.log'): marker(f,'FortressEngine.vcxproj ->')
    require('fortress_foundation_acceptance' in links['build.log'],'foundation executable missing')
    passed=re.findall(r'^\s*(\d+)/307 Test\s+#\s*(\d+):\s+(\S+)\s+\.+\s+Passed\s+([0-9.]+) sec',raw['native-ctest.log'],re.M)
    require(len(passed)==307 and {int(t[0]) for t in passed}==set(range(1,308)) and {int(t[1]) for t in passed}==set(range(1,308)),'CTest IDs incomplete or duplicated')
    current=json.loads((validation/'stage373/registered.json').read_text())['tests']; historic=json.loads((validation/'stage371-registered.json').read_text())['tests']
    require(len(current)==len(historic)==307 and {t[2] for t in passed}=={t['name'] for t in current}=={t['name'] for t in historic},'frozen CTest names mismatch')
    marker('native-ctest.log','100% tests passed, 0 tests failed out of 307')
    fixtures={p.relative_to(validation).as_posix() for p in validation.rglob('*.initial')}
    native=re.findall(r'^PASS (\S+\.initial)\s*$',raw['native-consumer.log'],re.M)
    managed=[x.replace('\\','/').split('/validation/',1)[-1] for x in re.findall(r'^MANAGED_FIXTURE_PASS (.*?\.initial)\s*$',raw['unity-runtime.log'],re.M)]
    require(len(fixtures)==len(native)==len(managed)==237 and set(native)==set(managed)==fixtures,'fixture paths incomplete or duplicated')
    for m in ('ALL_NATIVE_EXPORTS_PASS 213','CONTINUOUS_SIMULATION_PASS 10000 ticks','NATIVE_ABI_SMOKE_PASS feature=157 abi=1 x64','100 checkpoint cycles, 20000 simulated ticks','RETAINED_REPLAY_PASS 237/237'): marker('native-consumer.log',m)
    for m in ('MANAGED_LAYOUT_PASS 39 structures 274 fields','UNITY_LIFECYCLE_PASS at tick 20','MANAGED_GUARD_SNAPSHOT_PASS','MANAGED_ROUTE_HISTORY_PASS','MANAGED_RETAINED_REPLAY_PASS 237/237','MANAGED_SUSTAINED_PASS 20000 ticks','MANAGED_CONTINUOUS_PASS 10000 additional ticks','UNITY_WINDOWS_PLAYER_PASS'): marker('unity-runtime.log',m)
    for f in ('unity-create.log','unity-build.log'):
        marker(f,'Application will exit with return code 0')
        require(not re.search(r'\berror CS\d+:',raw[f]),f'{f}: C# compile error')
    marker('unity-build.log','UNITY_WINDOWS_PLAYER_BUILD_PASS'); marker('unity-build.log','Build Finished, Result: Success.')
    require('Exception:' not in raw['unity-runtime.log'] and 'DllNotFoundException' not in raw['unity-runtime.log'],'runtime exception')
    require('CS0618' not in raw['unity-build.log'],'obsolete build API warning persists')
    foundation_marker='FOUNDATION_DEPENDENT_RESCUE_PASS '+' '.join(f'{k}={v}' for k,v in FOUNDATION.items())
    marker('foundation-acceptance.log',foundation_marker)
    require(foundation_marker in (validation/'stage373/foundation-final.log').read_text(),'foundation milestone mismatch with Linux')
    proof=raw['unity-runtime-pass.txt'].splitlines()
    require(proof and proof[0]=='UNITY_WINDOWS_PLAYER_PASS' and len(proof)==10 and dict(line.split('=',1) for line in proof[1:])==PROOF,'runtime proof mismatch')
    memory=prior.memory_evidence(raw['unity-runtime.log']);require(memory['status']=='PASS','missing memory evidence')
    samples=memory['samples']; memory.update(baseline_private_bytes=samples[0][1],peak_private_bytes=max(s[1] for s in samples),final_private_bytes=samples[-1][1],net_growth_bytes=samples[-1][1]-samples[0][1])
    # Optional aggregate proof: recorded equality is distinct from directly hashing the two binaries.
    aggregate='NOT_SUPPLIED'; dll='NOT_INDEPENDENTLY_VERIFIED'; hashes=None
    if status:
        state=json.loads(read(status)); require(state.get('version')=='0.35.8d.4d.2g.3d.73' and state.get('feature')==157 and state.get('abi')==1,'aggregate version mismatch')
        require(state.get('status')=='WINDOWS_UNITY_PLATFORM_PASS' and all(state.get(k)=='PASS' for k in ('nativeBuild','ctest','nativeAbiAndReplay','foundationRecovery','unityPlayerBuild','unityPlayerRuntime','memorySmoke')) and not state.get('failure'),'aggregate gates not all passed')
        require(run in state.get('evidence',''),'aggregate run mismatch')
        h=state.get('dllSha256'); p=state.get('playerDllSha256');require(isinstance(h,str) and isinstance(p,str) and re.fullmatch(r'[0-9a-fA-F]{64}',h) and h.lower()==p.lower(),'recorded DLL hash mismatch')
        hashes={'native':h.lower(),'player':p.lower()};aggregate='PASS_RECORDED';dll='EQUAL_RECORDED_HASHES'
    if native_dll or player_dll:
        require(native_dll and player_dll,'both binaries required'); nh=sha(native_dll);ph=sha(player_dll);require(nh==ph,'actual DLL mismatch');require(not hashes or nh==hashes['native'],'actual DLL differs from aggregate');dll='DIRECT_SHA256_MATCH';hashes={'native':nh,'player':ph}
    return {'release':'0.35.8d.4d.2g.3d.73','run':run,'classification':'PLATFORM_EXECUTION_VALIDATED_FROM_SUPPLIED_EVIDENCE','native_build':'PASS_LOG_EVIDENCE','linked_executables':len(links['build.log']),'preflight_targets':len(links['portability-preflight-build.log']),'primary_warnings':warnings,'ctest_pass':307,'ctest_wall_seconds':float(re.search(r'Total Test time \(real\) = ([\d.]+)',raw['native-ctest.log']).group(1)),'ctest_sum_seconds':round(sum(float(t[3]) for t in passed),2),'native_exports':213,'native_replays':len(native),'managed_replays':len(managed),'managed_layouts':39,'managed_fields':274,'foundation':FOUNDATION,'unity_build':'PASS_LOG_EVIDENCE','unity_runtime':'PASS_LOG_AND_PROOF_EVIDENCE','memory':memory,'aggregate_status':aggregate,'dll_identity':dll,'dll_hashes':hashes,'logs_sha256':{f:sha(logs/f) for f in FILES}}

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('logs',type=Path);p.add_argument('--status',type=Path);p.add_argument('--native-dll',type=Path);p.add_argument('--player-dll',type=Path);p.add_argument('--require-aggregate',action='store_true');a=p.parse_args()
    result=audit(a.logs,status=a.status,native_dll=a.native_dll,player_dll=a.player_dll)
    print(json.dumps(result,indent=2));sys.exit(2 if a.require_aggregate and result['aggregate_status']!='PASS_RECORDED' else 0)
