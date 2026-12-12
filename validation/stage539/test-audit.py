#!/usr/bin/env python3
"""Mutation tests only; synthetic full evidence never represents execution."""
import copy, importlib.util, json, sys, tempfile, zipfile
from pathlib import Path
import xml.etree.ElementTree as ET
spec=importlib.util.spec_from_file_location('audit',Path(__file__).with_name('audit-platform-evidence.py'))
a=importlib.util.module_from_spec(spec);spec.loader.exec_module(a)
def dump(obj): return json.dumps(obj,sort_keys=True).encode()
def pack(path,files):
    files={k:v for k,v in files.items() if k!='evidence-sha256.json'}
    files['evidence-sha256.json']=dump({'version':a.VERSION,'files':{k:a.sha(v) for k,v in files.items()}})
    with zipfile.ZipFile(path,'w',zipfile.ZIP_DEFLATED) as z:
        for k,v in files.items():z.writestr(k,v)
def reject(path,files,reason,preflight=False):
    pack(path,files)
    try:a.audit(path,preflight)
    except (ValueError,KeyError,TypeError,AttributeError,ET.ParseError):print('REJECT',reason)
    else:raise AssertionError('Accepted mutation: '+reason)
with zipfile.ZipFile(sys.argv[1]) as z: pre={n:z.read(n) for n in z.namelist()}
status=a.json_unique(pre['qualification-status.json'])
assert a.audit(Path(sys.argv[1]),True)['unity']=='NOT_RUN'
with tempfile.TemporaryDirectory() as d:
    path=Path(d)/'case.zip'
    f=copy.copy(pre);s=copy.copy(status);s['candidateEngineBlob']='0'*40;f['qualification-status.json']=dump(s);reject(path,f,'wrong candidate',True)
    f=copy.copy(pre);m=a.json_unique(f['current-input-sha256.json']);m['src/engine.cpp']='0'*64;f['current-input-sha256.json']=dump(m);s=copy.copy(status);s['manifestSha256']=a.sha(f['current-input-sha256.json']);s['sourceSha256']='0'*64;f['qualification-status.json']=dump(s);reject(path,f,'rehashed wrong source',True)
    f=copy.copy(pre);s=copy.copy(status);s['managedV5']='PASS';f['qualification-status.json']=dump(s);reject(path,f,'preflight falsely claiming execution',True)
    # Construct an explicitly synthetic complete-format archive to exercise
    # the full auditor branch, then mutate independent evidence gates.
    f=copy.copy(pre);s=copy.copy(status)
    s.update(status='WINDOWS_UNITY_PLATFORM_PASS',nativeOnly=False,verifyInputsOnly=False,dllSha256='a'*64,playerDllSha256='a'*64)
    for k in ('nativeBuild','ctest','nativeAbiAndReplay','foundationRecovery','unityPlayerBuild','unityPlayerRuntime','memorySmoke','managedV5'):s[k]='PASS'
    f['qualification-status.json']=dump(s)
    registry=a.json_unique(a.git('show',a.BASE+':validation/stage471/registry.json'))
    tests=sorted({n for g in registry.values() for n in g})
    _,fixtures=a.accepted_inputs()
    root=ET.Element('testsuites');suite=ET.SubElement(root,'testsuite')
    for n in tests:ET.SubElement(suite,'testcase',name=n,status='run')
    f['native-ctest.xml']=ET.tostring(root)
    names=a.NATIVE_LOGS+a.UNITY_LOGS
    for n in names:f[n]=b'SYNTHETIC TEST FORMAT ONLY\n'
    f['process-exits.json']=dump([{'log':n,'exitCode':0} for n in names])
    f['native-consumer.log']=('\n'.join(a.NATIVE_MARKERS+tuple('PASS '+p for p in sorted(fixtures)))+'\n').encode()
    f['foundation-acceptance.log']=b'FOUNDATION_DEPENDENT_RESCUE_PASS'
    f['unity-build-pass.txt']=b'UNITY_WINDOWS_PLAYER_BUILD_PASS\nBackend=Mono\nUnity=SYNTHETIC\n'
    f['unity-runtime-pass.txt']=('UNITY_WINDOWS_PLAYER_PASS\n'+'\n'.join(k+'='+v for k,v in a.PROOF.items())).encode()
    f['unity-runtime.log']=('\n'.join(a.UNITY_MARKERS+tuple('MANAGED_FIXTURE_PASS C:/synthetic/validation/'+p for p in sorted(fixtures))+tuple('WINDOWS_MEMORY_SAMPLE cycle=%d privateBytes=1000000 workingSetBytes=2000000'%c for c in list(range(10,101,10))+[101]))+'\n').encode()
    pack(path,f);assert a.audit(path)['unity']=='PASS_RECORDED';print('PASS synthetic full-format audit (not execution)')
    g=copy.copy(f);g['unity-runtime.log']=g['unity-runtime.log'].replace(b'MANAGED_V5_OVERLOAD_RECOVERY_PASS',b'MISSING_V5');reject(path,g,'missing v5 managed marker')
    g=copy.copy(f);t=copy.copy(s);t['playerDllSha256']='b'*64;g['qualification-status.json']=dump(t);reject(path,g,'DLL substitution')
    g=copy.copy(f);receipts=a.json_unique(g['process-exits.json']);receipts[0]['exitCode']=1;g['process-exits.json']=dump(receipts);reject(path,g,'nonzero exit')
    g=copy.copy(f);g['native-ctest.xml']=g['native-ctest.xml'].replace(b'status="run"',b'status="notrun"',1);reject(path,g,'not-run native test')
    g=copy.copy(f);g['unity-runtime.log']=g['unity-runtime.log'].replace(b'privateBytes=1000000',b'privateBytes=100000000',1).replace(b'cycle=20 privateBytes=1000000',b'cycle=20 privateBytes=300000000');reject(path,g,'memory over budget')
    g=copy.copy(f);g['unity-runtime.log']=g['unity-runtime.log'].replace(b'MANAGED_FIXTURE_PASS',b'MISSING_FIXTURE',1);reject(path,g,'missing managed fixture')
print('PASS Stage539 audit mutation suite; no licensed execution claimed')
