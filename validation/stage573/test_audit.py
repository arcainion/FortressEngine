#!/usr/bin/env python3
"""Audit the actual CI preflight and synthetic positive/negative contract cases.
Synthetic logs exercise the auditor only; they are not platform evidence."""
import copy, tempfile, sys, zipfile
from pathlib import Path
from contract import *
from audit_evidence import audit
def enc(x):return json.dumps(x,sort_keys=True).encode()
def bundle(path,files):
    f=dict(files);f.pop('evidence-sha256.json',None)
    f['evidence-sha256.json']=enc({'version':VERSION,'files':{n:sha(b) for n,b in f.items()}})
    with zipfile.ZipFile(path,'w',zipfile.ZIP_DEFLATED) as z:
        for n,b in f.items():z.writestr(n,b)
def rejected(fn,label):
    try:fn()
    except Exception:print('PASS rejected '+label);return
    raise AssertionError('Accepted invalid '+label)
def main(preflight,reference,directory):
    reference=Path(reference);ref=obj(reference.read_bytes())
    require(audit(preflight,reference,True)['unity']=='NOT_RUN','Actual preflight misclassified')
    rejected(lambda:audit(preflight,reference),'preflight as execution')
    with zipfile.ZipFile(preflight) as z:pre={n:z.read(n) for n in z.namelist()}
    with tempfile.TemporaryDirectory() as td:
        path=Path(td)/'synthetic.zip'
        s=obj(pre['qualification-status.json'])
        s.update(status='WINDOWS_UNITY_PLATFORM_PASS',verifyInputsOnly=False,nativeOnly=False,dllSha256='a'*64,playerDllSha256='a'*64)
        s.update({k:'PASS' for k in NATIVE_GATES+UNITY_GATES})
        f={**pre,'qualification-status.json':enc(s)}
        for n in NATIVE_LOGS+UNITY_LOGS:f[n]=b'SYNTHETIC AUDITOR TEST ONLY\n'
        f['native-consumer.log']=('\n'.join(NATIVE_MARKERS+tuple('PASS '+p for p in ref['fixtures']))+'\n').encode()
        f['foundation-acceptance.log']=b'FOUNDATION_DEPENDENT_RESCUE_PASS\n'
        f['boundary-export.log']=b'MANAGED_BOUNDARY_EXPORT mode=strength tick=43 replay=PASS\nMANAGED_BOUNDARY_EXPORT mode=demolition tick=56 replay=PASS\nPASS Stage571 exportManaged\n'
        f['native-ctest.xml']=('<testsuite>'+''.join('<testcase name="'+n+'" status="run"/>' for n in ref['tests'])+'</testsuite>').encode()
        f['process-exits.json']=enc([{'log':n,'exitCode':0} for n in NATIVE_LOGS+UNITY_LOGS])
        for n in BOUNDARIES:f[n]=(Path(directory)/n).read_bytes()
        f['boundary-fixtures-sha256.json']=enc(ref['boundaries'])
        f['unity-build-pass.txt']=b'UNITY_WINDOWS_PLAYER_BUILD_PASS\nUnity=SYNTHETIC\nBackend=Mono\n'
        f['unity-runtime-pass.txt']=('UNITY_WINDOWS_PLAYER_PASS\n'+'\n'.join(k+'='+v for k,v in PROOF.items())+'\n').encode()
        logs=[m for m in UNITY_MARKERS if not m.startswith('WINDOWS_MEMORY_SMOKE_PASS')]
        logs+=['MANAGED_FIXTURE_PASS X:/validation/'+p for p in ref['fixtures']]
        logs+=[f'WINDOWS_MEMORY_SAMPLE cycle={c} privateBytes=100000 workingSetBytes=90000' for c in list(range(10,101,10))+[101]]
        logs+=['WINDOWS_MEMORY_SMOKE_PASS samples=11 baselinePrivateBytes=100000 peakPrivateBytes=100000 finalPrivateBytes=100000 growthBytes=0 limitBytes=67108864']
        f['unity-runtime.log']=('\n'.join(logs)+'\n').encode()
        bundle(path,f);require(audit(path,reference)['unity']=='PASS_RECORDED','Synthetic valid full record')
        print('PASS synthetic full schema (NOT EXECUTION)')
        native={n:b for n,b in f.items() if n in NATIVE_FILES}
        ns=dict(s,status='WINDOWS_NATIVE_PASS_UNITY_NOT_RUN',nativeOnly=True,playerDllSha256=None)
        ns.update({k:'NOT_RUN' for k in UNITY_GATES});native['qualification-status.json']=enc(ns)
        native['process-exits.json']=enc([{'log':n,'exitCode':0} for n in NATIVE_LOGS])
        bundle(path,native);require(audit(path,reference,False,True)['unity']=='NOT_RUN','Native classification')
        rejected(lambda:audit(path,reference),'native as licensed')
        def change(label,fn):
            bad=dict(f);fn(bad);bundle(path,bad);rejected(lambda:audit(path,reference),label)
        def status(b,**kw):b['qualification-status.json']=enc(dict(s,**kw))
        change('wrong checkout',lambda b:status(b,checkoutCommit='0'*40))
        change('DLL mismatch',lambda b:status(b,playerDllSha256='b'*64))
        change('failed execution gate',lambda b:status(b,managed2h='NOT_RUN'))
        change('missing native receipt',lambda b:b.update({'process-exits.json':enc([{'log':n,'exitCode':0} for n in NATIVE_LOGS+UNITY_LOGS[:-1]])}))
        change('nonzero process',lambda b:b.update({'process-exits.json':enc([{'log':n,'exitCode':int(n=='unity-runtime.log')} for n in NATIVE_LOGS+UNITY_LOGS])}))
        change('altered boundary bytes with recomputed archive hashes',lambda b:b.update({'demolition.before':b'wrong','boundary-fixtures-sha256.json':enc(dict(ref['boundaries'],**{'demolition.before':sha(b'wrong')}))}))
        change('missing managed boundary',lambda b:b.update({'unity-runtime.log':b['unity-runtime.log'].replace(b'MANAGED_2H_ALL_BOUNDARIES_PASS 2/2',b'MISSING')}))
        change('invalid memory sample',lambda b:b.update({'unity-runtime.log':b['unity-runtime.log'].replace(b'privateBytes=100000',b'privateBytes=0',1)}))
        change('missing CTest case',lambda b:b.update({'native-ctest.xml':b'<testsuite/>'}))
        change('extra archive file',lambda b:b.update({'untrusted.txt':b'bad'}))
        change('duplicate JSON key',lambda b:b.update({'qualification-status.json':b'{"status":"a","status":"b"}'}))
        bundle(path,f)
        with zipfile.ZipFile(path,'a') as z:z.writestr('unity-runtime.log','duplicate')
        rejected(lambda:audit(path,reference),'duplicate archive entry')
    print('PASS Stage573 audit contract; no licensed Unity execution')
if __name__=='__main__':main(*sys.argv[1:])
