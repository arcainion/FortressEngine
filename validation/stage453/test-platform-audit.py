#!/usr/bin/env python3
"""Synthetic unit-test bundles, generated only in temporary storage. Never platform evidence."""
import importlib.util, json, tempfile, zipfile, xml.etree.ElementTree as ET
from pathlib import Path
spec=importlib.util.spec_from_file_location('auditor',Path(__file__).with_name('audit-platform-evidence.py')); a=importlib.util.module_from_spec(spec); spec.loader.exec_module(a)
mb=(a.FROZEN/'freeze-manifest.json').read_bytes(); rb=(a.FROZEN/'registry.json').read_bytes(); m=json.loads(mb)
names=sorted(n for g in json.loads(rb).values() for n in g); fixtures=sorted(p.removeprefix('validation/') for p in m['inputs'] if p.endswith('.initial'))
def base(full):
    logs=a.NATIVE_LOGS+(a.UNITY_LOGS if full else ())
    f={n:b'SYNTHETIC UNIT TEST ONLY\n' for n in logs}
    state=dict(version=a.VERSION,feature=215,abi=1,status='WINDOWS_UNITY_PLATFORM_PASS' if full else 'WINDOWS_NATIVE_PASS_UNITY_NOT_RUN',failure=None,nativeOnly=not full,manifestSha256=a.sha(mb),registrySha256=a.sha(rb),sourceSha256=m['inputs']['src/engine.cpp'],dllSha256='a'*64,playerDllSha256='a'*64 if full else None)
    state.update({k:'PASS' for k in ('frozenInputsBefore','frozenInputsAfter','nativeBuild','ctest','nativeAbiAndReplay','foundationRecovery')}); state.update({k:'PASS' if full else 'NOT_RUN' for k in ('unityPlayerBuild','unityPlayerRuntime','memorySmoke')})
    f['qualification-status.json']=json.dumps(state).encode('utf-8-sig'); f['process-exits.json']=json.dumps([dict(log=n,exitCode=0) for n in logs]).encode()
    xml=ET.Element('testsuite'); [ET.SubElement(xml,'testcase',name=n,status='run') for n in names]; f['native-ctest.xml']=ET.tostring(xml)
    f['native-consumer.log']=('\n'.join(a.NATIVE_MARKERS+tuple('PASS '+p for p in fixtures))+'\n').encode('utf-16')
    f['foundation-acceptance.log']=b'FOUNDATION_DEPENDENT_RESCUE_PASS\n'
    if full:
        f['unity-build-pass.txt']=b'UNITY_WINDOWS_PLAYER_BUILD_PASS\nUnity=synthetic\nBackend=Mono\n'
        f['unity-runtime-pass.txt']=('UNITY_WINDOWS_PLAYER_PASS\n'+'\n'.join(k+'='+v for k,v in a.PROOF.items())).encode()
        f['unity-runtime.log']=('\n'.join(a.UNITY_MARKERS+tuple('MANAGED_FIXTURE_PASS C:\\synthetic\\validation\\'+p.replace('/','\\') for p in fixtures)+tuple(f'WINDOWS_MEMORY_SAMPLE cycle={i} privateBytes={10000000+i} workingSetBytes=20000000' for i in list(range(10,101,10))+[101]))+'\n').encode()
    return f

def edit_json(f,name,edit):
    x=json.loads(a.decode(f[name])); edit(x); f[name]=json.dumps(x).encode()
def edit_xml(f,edit):
    x=ET.fromstring(f['native-ctest.xml']); edit(x); f['native-ctest.xml']=ET.tostring(x)
def run(label,full=True,mutate=None,rehash=True,passes=False):
    f=base(full)
    def index(): return json.dumps({'version':a.VERSION,'files':{k:a.sha(v) for k,v in f.items() if k!='evidence-sha256.json'}}).encode()
    f['evidence-sha256.json']=index()
    if mutate: mutate(f)
    if rehash: f['evidence-sha256.json']=index()
    with tempfile.TemporaryDirectory() as d:
        p=Path(d)/'synthetic.zip'
        with zipfile.ZipFile(p,'w') as z:
            for k,v in f.items(): z.writestr(k,v)
        try: result=a.audit(p)
        except (ValueError,KeyError) as e:
            assert not passes,(label,str(e)); print('PASS rejection:',label,'-',e)
        else:
            assert passes,(label,result); assert result['series_closed'] is False and (result['unity']=='PASS_RECORDED')==full; print('PASS accepted synthetic:',label)
run('full schema',passes=True)
run('native-only schema',full=False,passes=True)
run('tampered log hash',mutate=lambda f:f.update({'build.log':b'changed'}),rehash=False)
run('wrong test name',mutate=lambda f:edit_xml(f,lambda x:x[0].set('name','unregistered')))
run('duplicate test name',mutate=lambda f:edit_xml(f,lambda x:x[0].set('name',x[1].get('name'))))
run('failing test',mutate=lambda f:edit_xml(f,lambda x:ET.SubElement(x[0],'failure')))
run('nonzero exit',mutate=lambda f:edit_json(f,'process-exits.json',lambda x:x[0].update(exitCode=1)))
run('wrong source hash',mutate=lambda f:edit_json(f,'qualification-status.json',lambda x:x.update(sourceSha256='b'*64)))
run('wrong player DLL',mutate=lambda f:edit_json(f,'qualification-status.json',lambda x:x.update(playerDllSha256='b'*64)))
run('missing runtime marker',mutate=lambda f:f.update({'unity-runtime.log':f['unity-runtime.log'].replace(b'MANAGED_RESUMABLE_THERMAL_EGRESS_PASS',b'')}))
run('missing fixture',mutate=lambda f:f.update({'native-consumer.log':a.decode(f['native-consumer.log']).replace('PASS '+fixtures[0]+'\n','').encode()}))
run('memory growth',mutate=lambda f:f.update({'unity-runtime.log':f['unity-runtime.log'].replace(b'privateBytes=10000101',b'privateBytes=1000000000')}))
run('missing proof',mutate=lambda f:f.pop('unity-runtime-pass.txt'))
run('blocked status',mutate=lambda f:edit_json(f,'qualification-status.json',lambda x:x.update(status='FAIL_OR_BLOCKED')))
print('14/14 synthetic audit cases passed. NO WINDOWS OR UNITY EXECUTION.')
