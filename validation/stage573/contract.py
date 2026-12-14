"""Current-series evidence contract. The reference is a trusted CI artifact,
never a file supplied by the owner with a submitted platform archive."""
import hashlib, json, re
VERSION = '0.35.8d.4d.2h.49'
BASE = '0a9421751171cb607ee1e5a223604b0c4c5510c4'
ENGINE = 'd9aecc69610db6174e11e591c25c4ef788236d3e'
PORTABILITY = '8ce50e7bf4fd522239dd1a474387adddd96baa66'
PATHS = ('src','include','tests','CMakeLists.txt','Unity','validation/platform',
         'validation/stage373/foundation-rescue-experiment.cpp','validation/stage471/registry.json')
EXTRA = ('Qualify-WindowsUnity-2h.ps1','validation/stage571/qualification.cpp','validation/stage572/Fortress2hSmoke.cs',
         'validation/stage572/boundary/CMakeLists.txt','validation/stage572/boundary/expected-hashes.json')
BOUNDARIES = tuple(f'{m}.{s}' for m in ('strength','demolition') for s in ('initial','before','after','expected','journal'))
NATIVE_LOGS = ('cmake-version.log','configure.log','native-preflight-build.log','portability-preflight-build.log',
               'build.log','native-ctest.log','native-consumer.log','foundation-acceptance.log','boundary-configure.log','boundary-build.log','boundary-export.log')
UNITY_LOGS = ('unity-create.log','unity-build.log','unity-runtime.log')
PREFLIGHT = {'qualification-status.json','current-input-sha256.json','evidence-sha256.json'}
NATIVE_FILES = PREFLIGHT | set(NATIVE_LOGS+BOUNDARIES+('native-ctest.xml','process-exits.json','boundary-fixtures-sha256.json'))
FULL_FILES = NATIVE_FILES | set(UNITY_LOGS+('unity-build-pass.txt','unity-runtime-pass.txt'))
NATIVE_MARKERS = ('ALL_NATIVE_EXPORTS_PASS 292','NATIVE_ABI_SMOKE_PASS feature=225 abi=1 x64',
                  'CONTINUOUS_SIMULATION_PASS 10000 ticks','RETAINED_REPLAY_PASS 433/433')
UNITY_MARKERS = ('MANAGED_LAYOUT_PASS 39 structures 274 fields','UNITY_LIFECYCLE_PASS',
 'MANAGED_GUARD_SNAPSHOT_PASS','MANAGED_ROUTE_HISTORY_PASS','MANAGED_STRUCTURAL_THERMAL_PASS',
 'MANAGED_STRUCTURAL_PHASES_PASS','MANAGED_STRUCTURAL_MAGMA_PASS','MANAGED_STRUCTURAL_STRENGTH_PASS',
 'MANAGED_ITEM_ENTHALPY_PASS','MANAGED_BASALT_RECOVERY_PASS','MANAGED_BASALT_PROVENANCE_PASS',
 'MANAGED_FAIR_THERMAL_EGRESS_PASS','MANAGED_SHARED_THERMAL_EGRESS_PASS','MANAGED_RESUMABLE_THERMAL_EGRESS_PASS',
 'MANAGED_RETAINED_REPLAY_PASS 433/433','MANAGED_SUSTAINED_PASS 20000 ticks',
 'MANAGED_CONTINUOUS_PASS 10000 additional ticks','WINDOWS_MEMORY_SMOKE_PASS samples=11',
 'MANAGED_2H_BOUNDARY_PASS mode=strength tick=43 envelope=172 replay=PASS',
 'MANAGED_2H_BOUNDARY_PASS mode=demolition tick=56 envelope=172 replay=PASS',
 'MANAGED_2H_ALL_BOUNDARIES_PASS 2/2','UNITY_WINDOWS_PLAYER_PASS')
PROOF = {'feature':'225','abi':'1','layouts':'39','fields':'274','fixtures':'433','paired_ticks':'20000',
 'continuous_ticks':'10000','memory_smoke':'PASS','memory_samples':'11',**{k:'PASS' for k in
 ('coupled_heat','coupled_phases','coupled_magma','coupled_strength','item_enthalpy','basalt_recovery',
  'basalt_provenance','fair_thermal_egress','shared_thermal_egress')}}
NATIVE_GATES=('nativeBuild','ctest','nativeAbiAndReplay','foundationRecovery','boundaryExport')
UNITY_GATES=('unityPlayerBuild','unityPlayerRuntime','memorySmoke','managed2h')
def require(ok,msg):
    if not ok: raise ValueError(msg)
def sha(data): return hashlib.sha256(data).hexdigest()
def decode(data): return data.decode('utf-16' if data.startswith((b'\xff\xfe',b'\xfe\xff')) else 'utf-8-sig')
def obj(data):
    def pairs(items):
        out={}
        for k,v in items:
            require(k not in out,'Duplicate JSON key: '+k)
            out[k]=v
        return out
    return json.loads(decode(data),object_pairs_hook=pairs)
def digest(v): return isinstance(v,str) and re.fullmatch(r'[0-9a-fA-F]{64}',v) is not None
