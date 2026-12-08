"""Exercise evidence audit; fabricated statuses and binaries are temporary unit-test inputs only."""
from pathlib import Path
import hashlib, json, shutil, tempfile, importlib.util, sys
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location('closure_audit',here/'audit-release.py');a=importlib.util.module_from_spec(spec);spec.loader.exec_module(a)
source=here/'windows-73'
real=a.audit(source);assert real['aggregate_status']=='NOT_SUPPLIED' and real['dll_identity']=='NOT_INDEPENDENTLY_VERIFIED'; print('PASS actual twelve supplied files; aggregate deliberately unverified')
with tempfile.TemporaryDirectory() as td:
    tmp=Path(td); logs=tmp/'logs';shutil.copytree(source,logs)
    def reject(name, f):
        try: f()
        except (ValueError, FileNotFoundError, KeyError): print('REJECTED',name)
        else: raise AssertionError(name)
    def mutation(file, fn, name):
        p=logs/file; old=p.read_bytes(); p.write_text(fn(a.read(p)),encoding='utf-8');reject(name,lambda:a.audit(logs));p.write_bytes(old)
    mutation('configure.log',lambda s:s.replace(real['run'],'wrong-run'),'inconsistent run')
    mutation('build.log',lambda s:s+'\nerror C2526: injected\n','compiler error')
    mutation('native-ctest.log',lambda s:s.replace('safe_thermal_route_tests','wrong_test'),'wrong frozen CTest name')
    mutation('native-consumer.log',lambda s:s.replace('stage318-fixtures/concurrent_collapse.initial','stage318-fixtures/cross_component.initial'),'duplicate fixture path')
    mutation('foundation-acceptance.log',lambda s:s.replace('recovered=193','recovered=194'),'foundation milestone drift')
    mutation('unity-runtime.log',lambda s:s.replace('cycle=10 privateBytes=208224256','cycle=10 privateBytes=0'),'zero memory sample')
    mutation('unity-runtime-pass.txt',lambda s:s.replace('memory_smoke=PASS','memory_smoke=FAIL'),'failed runtime proof')
    # The following state and binary bytes are synthetic; never retained as platform evidence.
    d1=tmp/'native.dll'; d2=tmp/'player.dll';d1.write_bytes(b'unit-test-only');d2.write_bytes(d1.read_bytes());h=hashlib.sha256(d1.read_bytes()).hexdigest()
    state={'version':real['release'],'feature':157,'abi':1,'status':'WINDOWS_UNITY_PLATFORM_PASS','evidence':real['run'],'failure':None,'dllSha256':h,'playerDllSha256':h,**{k:'PASS' for k in ('nativeBuild','ctest','nativeAbiAndReplay','foundationRecovery','unityPlayerBuild','unityPlayerRuntime','memorySmoke')}}
    p=tmp/'status.json';p.write_text(json.dumps(state));assert a.audit(logs,status=p)['dll_identity']=='EQUAL_RECORDED_HASHES';assert a.audit(logs,status=p,native_dll=d1,player_dll=d2)['dll_identity']=='DIRECT_SHA256_MATCH';print('PASS synthetic consistent aggregate and binary-match branches')
    state['playerDllSha256']='0'*64;p.write_text(json.dumps(state));reject('unequal recorded hashes',lambda:a.audit(logs,status=p));state['playerDllSha256']=h;p.write_text(json.dumps(state));d2.write_bytes(b'wrong');reject('unequal binary hashes',lambda:a.audit(logs,status=p,native_dll=d1,player_dll=d2))
    state['memorySmoke']='FAIL';p.write_text(json.dumps(state));reject('failed aggregate gate',lambda:a.audit(logs,status=p))
print('PASS ten negative cases; no synthetic platform evidence retained')
