#!/usr/bin/env python3
"""Offline consistency audit, not independent execution or attestation.
Supply the reference from successful trusted Stage572 CI, not the archive owner."""
import argparse, sys, zipfile
import xml.etree.ElementTree as ET
from pathlib import Path
from contract import *
def audit(bundle,reference,allow_preflight=False,allow_native=False):
    ref=obj(Path(reference).read_bytes())
    require((ref['version'],ref['baseline'],ref['engine'],ref['portability'])==(VERSION,BASE,ENGINE,PORTABILITY),'Reference identity')
    require(re.fullmatch(r'[0-9a-f]{40}',ref['checkout']) is not None,'Reference checkout')
    blobs=ref['blobs']; accepted=ref['hashes']
    require(set(blobs)==set(accepted) and blobs['src/engine.cpp']==ENGINE and blobs['tests/physical_bridge_atomic.cpp']==PORTABILITY and set(EXTRA)<=set(blobs),'Reference inventory')
    require(all(isinstance(v,list) and 1<=len(v)<=2 and all(digest(h) for h in v) for v in accepted.values()),'Reference hashes')
    require(len(ref['tests'])==len(set(ref['tests']))==589 and len(ref['fixtures'])==len(set(ref['fixtures']))==433,'Reference test inventory')
    require(set(ref['fixtures'])=={p[len('validation/'):] for p in blobs if p.endswith('.initial')},'Reference fixture inventory')
    require(set(ref['boundaries'])==set(BOUNDARIES) and all(digest(v) for v in ref['boundaries'].values()),'Reference boundaries')
    with zipfile.ZipFile(bundle) as z:
        entries=z.namelist()
        require(len(entries)==len(set(entries)) and set(entries)<=FULL_FILES,'Unknown or duplicate archive entry')
        require(sum(i.file_size for i in z.infolist())<=128*1024*1024,'Archive exceeds 128 MiB')
        require(z.testzip() is None,'Archive CRC')
        files={n:z.read(n) for n in entries}
    def j(n): return obj(files[n])
    def txt(n): return decode(files[n])
    def marks(n,ms):
        t=txt(n);require(all(any(l==m or l.startswith(m+' ') or l.startswith(m+';') for l in t.splitlines()) for m in ms),'Missing marker: '+n);return t
    index=j('evidence-sha256.json')
    require(index['version']==VERSION and set(index['files'])==set(files)-{'evidence-sha256.json'},'Archive hash inventory')
    require(all(sha(files[n])==h for n,h in index['files'].items()),'Archive hash mismatch')
    s=j('qualification-status.json')
    require((s['version'],s['baselineCommit'],s['candidateEngineBlob'],s['portabilityTestBlob'],s['checkoutCommit'],s['feature'],s['abi'])==
            (VERSION,BASE,ENGINE,PORTABILITY,ref['checkout'],225,1),'Candidate identity')
    manifest=j('current-input-sha256.json')
    require(set(manifest)==set(blobs) and all(h in accepted[n] for n,h in manifest.items()),'Input hash mismatch')
    require(s['manifestSha256']==sha(files['current-input-sha256.json']) and s['registrySha256']==manifest['validation/stage471/registry.json'] and s['sourceSha256']==manifest['src/engine.cpp'],'Manifest linkage')
    require(s['frozenInputsBefore']==s['frozenInputsAfter']=='PASS' and not s['failure'],'Frozen input or execution failed')
    require(type(s['nativeOnly']) is bool and type(s['verifyInputsOnly']) is bool,'Invalid status flags')
    result={'version':VERSION,'checkout':ref['checkout'],'source_blob':ENGINE,'input_count':len(blobs),
            'evidence_integrity':'PASS','windows_native':'NOT_RUN','unity':'NOT_RUN','series_closed':False,
            'owner_provenance_accepted':False,'note':'Recorded consistency only; no independent execution or attestation.'}
    if s['status']=='INPUTS_VERIFIED_UNITY_NOT_RUN':
        require(allow_preflight and s['verifyInputsOnly'] and not s['nativeOnly'] and set(files)==PREFLIGHT,'Preflight not accepted as execution')
        require(all(s[k]=='NOT_RUN' for k in NATIVE_GATES+UNITY_GATES) and not s['dllSha256'] and not s['playerDllSha256'],'Preflight execution claim')
        return result
    full=s['status']=='WINDOWS_UNITY_PLATFORM_PASS'
    require(full or (allow_native and s['status']=='WINDOWS_NATIVE_PASS_UNITY_NOT_RUN'),'Licensed platform execution absent')
    require(not s['verifyInputsOnly'] and s['nativeOnly']==(not full) and set(files)==(FULL_FILES if full else NATIVE_FILES),'Mode or archive inventory mismatch')
    require(all(s[k]=='PASS' for k in NATIVE_GATES) and digest(s['dllSha256']),'Native gate incomplete')
    receipts=j('process-exits.json');names=[x['log'] for x in receipts]
    require(len(names)==len(set(names)) and set(names)==set(NATIVE_LOGS+(UNITY_LOGS if full else ())) and all(type(x['exitCode']) is int and x['exitCode']==0 for x in receipts),'Process receipts')
    require(all(files[n].strip() for n in names),'Empty process log')
    cases=ET.fromstring(files['native-ctest.xml']).findall('.//testcase')
    require(len(cases)==589 and sorted(c.get('name') for c in cases)==sorted(ref['tests']) and all(c.get('status')=='run' and all(c.find(k) is None for k in ('failure','error','skipped')) for c in cases),'CTest inventory or result')
    native=marks('native-consumer.log',NATIVE_MARKERS)
    require(sorted(re.findall(r'^PASS (.+\.initial)\s*$',native,re.M))==sorted(ref['fixtures']),'Native replay inventory')
    marks('foundation-acceptance.log',('FOUNDATION_DEPENDENT_RESCUE_PASS',))
    marks('boundary-export.log',('MANAGED_BOUNDARY_EXPORT mode=strength tick=43 replay=PASS','MANAGED_BOUNDARY_EXPORT mode=demolition tick=56 replay=PASS','PASS Stage571 exportManaged'))
    boundary={n:sha(files[n]) for n in BOUNDARIES}
    require(boundary==j('boundary-fixtures-sha256.json')==ref['boundaries'],'Independent boundary fixture hash mismatch')
    result.update(windows_native='PASS_RECORDED',native_ctest=589,native_replays=433,boundary_hashes=10)
    if not full:
        require(all(s[k]=='NOT_RUN' for k in UNITY_GATES) and not s['playerDllSha256'],'Native-only Unity claim')
        return result
    require(all(s[k]=='PASS' for k in UNITY_GATES) and digest(s['playerDllSha256']) and s['dllSha256'].lower()==s['playerDllSha256'].lower(),'Unity gates or player DLL mismatch')
    build=marks('unity-build-pass.txt',('UNITY_WINDOWS_PLAYER_BUILD_PASS','Backend=Mono'))
    require(re.search(r'^Unity=\S+',build,re.M) is not None,'Unity version absent')
    runtime=marks('unity-runtime.log',UNITY_MARKERS)
    paths=re.findall(r'^MANAGED_FIXTURE_PASS (.+\.initial)\s*$',runtime,re.M)
    normalized=[p.replace('\\','/').rsplit('/validation/',1)[-1] for p in paths]
    require(sorted(normalized)==sorted(ref['fixtures']),'Managed replay inventory')
    proof=txt('unity-runtime-pass.txt').splitlines()
    require(proof and proof[0]=='UNITY_WINDOWS_PLAYER_PASS','Runtime proof')
    pairs=[x.split('=',1) for x in proof[1:]]
    require(all(len(p)==2 for p in pairs) and len(pairs)==len(dict(pairs)) and dict(pairs)==PROOF,'Runtime proof fields')
    samples=[tuple(map(int,m)) for m in re.findall(r'^WINDOWS_MEMORY_SAMPLE cycle=(\d+) privateBytes=(\d+) workingSetBytes=(\d+)\s*$',runtime,re.M)]
    require([m[0] for m in samples]==list(range(10,101,10))+[101] and all(p>0 and w>0 for _,p,w in samples),'Memory sample inventory')
    baseline=samples[0][1];peak=max(x[1] for x in samples);final=samples[-1][1]
    growth=peak-baseline
    require(growth<=64*1024*1024,'Scoped memory ceiling exceeded')
    memory=f'WINDOWS_MEMORY_SMOKE_PASS samples=11 baselinePrivateBytes={baseline} peakPrivateBytes={peak} finalPrivateBytes={final} growthBytes={growth} limitBytes=67108864'
    require(memory in runtime.splitlines(),'Memory summary inconsistent')
    result.update(unity='PASS_RECORDED',managed_replays=433,managed_boundaries=2,memory_smoke='PASS_RECORDED',private_memory_growth_bytes=growth,total_rollback_memory='OPEN_SCOPED')
    return result
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('bundle');p.add_argument('reference')
    p.add_argument('--allow-preflight',action='store_true');p.add_argument('--allow-native',action='store_true');a=p.parse_args()
    try: print(json.dumps(audit(a.bundle,a.reference,a.allow_preflight,a.allow_native),sort_keys=True))
    except Exception as e: print('REJECT: '+str(e),file=sys.stderr);sys.exit(1)
