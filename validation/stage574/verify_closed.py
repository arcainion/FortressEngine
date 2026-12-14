#!/usr/bin/env python3
"""Validate the frozen owner-approved v2h.51 closure; no new execution claim."""
import argparse, copy, json, subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
PARENT='2f5bfdf8f5de38916f1430410b56da5879690f45'
PARENT_TREE='99043acf3cc97c8970076c5f713d8de640b5568a'
NATIVE='0a9421751171cb607ee1e5a223604b0c4c5510c4'
HARNESS='9ea75857fa63c2373ef192e4c2a34b8a590297e9'
ENGINE='d9aecc69610db6174e11e591c25c4ef788236d3e'
RECORD='validation/stage574/series-closure.json'
RECEIPT='validation/receipts/owner-platform-v2h50.json'
LEDGER='validation/stage572/native-acceptance.json'
CORE=["src","include","tests","Unity","CMakeLists.txt","validation/platform","validation/stage373/foundation-rescue-experiment.cpp","validation/stage471/registry.json"]
EXTRA=["Qualify-WindowsUnity-2h.ps1","validation/stage571/qualification.cpp","validation/stage572/Fortress2hSmoke.cs","validation/stage572/boundary/CMakeLists.txt","validation/stage572/boundary/expected-hashes.json"]
ALLOWED=set(["validation/stage574/series-closure.json","validation/stage574/verify_closed.py",".github/workflows/stage574-qualification.yml","ENGINEERING_V35_8D4D2H_51.md","ENGINEERING_ROADMAP.md","README.md"])
FROZEN={"src":"62fdea8e90379768d700adad83645cfb92fa03ca","include":"67178fbe9ab77feefa6addb6a1b4019005c76a63","tests":"f0ef3ca70c5f2413af715691f23f1bea681c13dd","Unity":"33c1052fb7066c367cb24a3b46b0a74056f7cf99","CMakeLists.txt":"eec5b8f4c56903e9d49d341594d02c798683e4a5","validation/platform":"dda91498ad51b3d1ebaed6d7859680e6680428a1","validation/stage373/foundation-rescue-experiment.cpp":"6783bf29b79084667a6fd9d6addbdbfe4ebdbb6a","validation/stage471/registry.json":"1fcfcc4252dedd6f0b3dea97791b20364051d582","Qualify-WindowsUnity-2h.ps1":"e5baa935ca0877e43f7087ed57a534eb491a4f60","validation/stage571/qualification.cpp":"aefef6c781ce2a1d270566d3b8d6b53b641cb564","validation/stage572/Fortress2hSmoke.cs":"dd734910a51ee0153544d8c7233e9b9d77bd0d85","validation/stage572/boundary/CMakeLists.txt":"2481e68fe04c394fd593a4881c3c50c9ae94d426","validation/stage572/boundary/expected-hashes.json":"5b75bad8ec33577051bef3cbac560100070d95f5","validation/stage571":"05ca1a4a60a07198d9b64c06ad87cbc4b5681dea","validation/stage572":"5ddb2bdc9aaf6f536c058609af9c0370478cd674","validation/stage573":"039deb9511c3dfe6d0266ace2c704d7be987de74",".github/workflows/stage572-qualification.yml":"c8fd87c0b6b351b07460bb835b537a2050e8830f","validation/receipts/owner-platform-v2h50.json":"7c5b536c817a1227fb1fd01576ea46c2568642c2","validation/stage572/native-acceptance.json":"296c7a33cfc59baffbbaa78129c5337272c2a761","src/engine.cpp":"d9aecc69610db6174e11e591c25c4ef788236d3e","tests/physical_bridge_atomic.cpp":"8ce50e7bf4fd522239dd1a474387adddd96baa66"}
# Independent constant approval and acceptance scope, not read from candidate record.
APPROVAL=json.loads("{\"date\":\"2026-12-14\",\"approved_by\":\"Project owner (explicit conversation approval)\",\"decision\":\"APPROVE_SERIES_CLOSURE\",\"statement\":\"I accept the provenance of the licensed Unity execution evidence and the scoped memory qualification. I approve formal closure of the v0.35.8d.4d.2h series. Proceed with v2h.51, commit and push the formal closure.\",\"provenance_accepted\":true,\"scoped_memory_accepted\":true,\"platform_evidence_sha256\":\"6f84ee53e816b08b519bb10b22a1727b1cacef268573bbaeabbe13c2dad40900\",\"platform_checkout\":\"9ea75857fa63c2373ef192e4c2a34b8a590297e9\",\"engine_blob\":\"d9aecc69610db6174e11e591c25c4ef788236d3e\"}")
SCOPE=json.loads("{\"structural_model\":\"Deterministic gameplay model, not certified physical engineering.\",\"rollback\":\"Scoped tested authoritative transactions and fault boundaries, not arbitrary whole-tick atomicity.\",\"memory\":\"Owner accepts scoped Windows process-memory smoke; total rollback memory remains OPEN_SCOPED, no universal maximum-world memory bound.\",\"scale\":\"Tested world sizes, populations and prepared scenarios only; no arbitrary-world liveness or performance SLA.\",\"provenance\":\"Owner-approved, independently consistency-audited records; not signed attestation or independent licensed execution. DLL equality is recorded hash equality; DLL bytes unavailable. Raw owner archive not published.\",\"future\":\"Changed production candidates require new applicable qualification.\"}")
ACCEPTANCE=json.loads("{\"native_workflows\":76,\"distinct_fault_positions\":13495,\"native_tests\":589,\"native_replays\":433,\"managed_replays\":433,\"frozen_inputs\":2069,\"managed_boundaries\":2,\"boundary_hashes\":10,\"process_exits\":14,\"evidence_hashes\":31,\"native_exports\":292,\"managed_layouts\":39,\"managed_fields\":274,\"feature\":225,\"abi\":1,\"save_envelope\":172,\"journal_ceiling\":210,\"paired_ticks\":20000,\"continuous_ticks\":10000,\"memory_samples\":11,\"private_growth_bytes\":8192,\"memory_limit_bytes\":67108864}")
def require(ok,msg):
    if not ok: raise ValueError(msg)
def git(*args):
    return subprocess.check_output(['git','-C',str(ROOT),*args],stderr=subprocess.PIPE)
def obj(ref,path):
    return git('rev-parse',ref+':'+path).decode().strip()
def parse(raw):
    def unique(items):
        result={}
        for k,v in items:
            require(k not in result,'Duplicate JSON key: '+k)
            result[k]=v
        return result
    return json.loads(raw,object_pairs_hook=unique)
def tree(ref,*paths):
    out={}
    for line in git('ls-tree','-rz',ref,'--',*paths).split(b'\0'):
        if not line: continue
        header,name=line.split(b'\t',1)
        mode,kind,sha=header.decode().split()
        require(kind=='blob' and mode in ('100644','100755'),'Unexpected tree entry')
        out[name.decode()]=(mode,sha)
    return out
def ancestor(a,b):
    return subprocess.run(['git','-C',str(ROOT),'merge-base','--is-ancestor',a,b]).returncode==0
def verify(ref,r):
    require(r['schema']=='FortressEngine.series-closure.v1' and r['series']=='0.35.8d.4d.2h' and r['release']=='0.35.8d.4d.2h.51','Release')
    require(r['status']=='CLOSED_OWNER_APPROVED' and r['technical_gates']=='PASS' and r['series_closed'] is True,'Closure status')
    require(r['closure_parent']==PARENT and r['closure_parent_tree']==PARENT_TREE and git('rev-parse',PARENT+'^{tree}').decode().strip()==PARENT_TREE,'Parent identity')
    require(git('rev-list','--parents','-n','1',ref).decode().split()==[ref,PARENT],'Closure must be direct single-parent commit')
    require(ancestor(NATIVE,HARNESS) and ancestor(HARNESS,PARENT),'Candidate ancestry')
    require(r['production_commit']==NATIVE and r['production_blob']==ENGINE and r['platform_checkout']==HARNESS,'Candidate identity')
    require(r['frozen_path_objects']==FROZEN and all(obj(ref,k)==v==obj(PARENT,k) for k,v in FROZEN.items()),'Frozen objects')
    require(tree(ref,*CORE)==tree(NATIVE,*CORE)==tree(HARNESS,*CORE),'Core differs')
    require(tree(ref,*EXTRA)==tree(HARNESS,*EXTRA),'Harness differs')
    # The entire pre-existing repository is preserved except two documentation indexes.
    before=tree(PARENT); after=tree(ref)
    require({k:v for k,v in before.items() if k not in ALLOWED}=={k:v for k,v in after.items() if k not in ALLOWED},'Unexpected repository change')
    require(set(after)-set(before)==ALLOWED-{'README.md','ENGINEERING_ROADMAP.md'} and not (set(before)-set(after)),'Closure inventory')
    allv=tree(NATIVE,'validation')
    fixtures={k:v for k,v in allv.items() if k.endswith(('.initial','.journal','.expected'))}
    initial={k for k in fixtures if k.endswith('.initial')}
    require(len(fixtures)==1299 and len(initial)==433 and all(k[:-8]+s in fixtures for k in initial for s in ('.journal','.expected')),'Fixture triples')
    require(fixtures=={k:v for k,v in tree(ref,'validation').items() if k.endswith(('.initial','.journal','.expected'))},'Fixture inventory changed')
    probes={k:v for k,v in allv.items() if k.endswith(('.cpp','.h','.hpp','.py')) and k!=EXTRA[1]}
    require(all(after.get(k)==v for k,v in probes.items()),'Probe dependency changed')
    inputs={**tree(NATIVE,*CORE),**fixtures,**probes,**tree(HARNESS,*EXTRA)}
    require(len(inputs)==2069,'Frozen input inventory')
    receipt=parse(git('show',PARENT+':'+RECEIPT)); a=receipt['audit']; q=receipt['additional_checks']; m=receipt['memory']
    require(r['platform_receipt']==receipt and a['checkout']==HARNESS and a['source_blob']==ENGINE,'Receipt binding')
    require(a['evidence_integrity']=='PASS' and a['windows_native']==a['unity']==a['memory_smoke']=='PASS_RECORDED' and a['native_ctest']==589 and a['native_replays']==a['managed_replays']==433 and a['managed_boundaries']==2 and a['boundary_hashes']==10 and a['input_count']==2069,'Audit gates')
    require(q['frozen_before']==q['frozen_after']=='PASS' and q['process_exits_zero']==14 and q['native_failures']==0 and q['dll_bytes_available'] is False and receipt['owner_archive']['hashed_files']==31 and receipt['independent_reference']['archive_digest_verified'] is True,'Additional receipt gates')
    require(m['samples']==11 and m['growth_bytes']==m['peak_private_bytes']-m['baseline_private_bytes']==8192 and m['limit_bytes']==67108864 and m['growth_bytes']<=m['limit_bytes'],'Memory scope')
    require(a['owner_provenance_accepted'] is False and a['series_closed'] is False and a['total_rollback_memory']=='OPEN_SCOPED','Historical receipt scope')
    l=parse(git('show',PARENT+':'+LEDGER))
    require(r['native_ledger_blob']==FROZEN[LEDGER] and l['nativeCandidate']==NATIVE and l['engineBlob']==ENGINE and l['nativeCI']=='PASS' and l['distinctFaultPositions']==13495 and len(l['workflows'])==len({x['id'] for x in l['workflows']})==76 and all(x['conclusion']=='success' for x in l['workflows']),'Native ledger')
    require(r['approval']==APPROVAL and r['approval']['platform_evidence_sha256']==receipt['owner_archive']['sha256'] and r['platform_status']=='WINDOWS_UNITY_PLATFORM_PASS_OWNER_ACCEPTED','Explicit owner approval')
    require(r['acceptance']==ACCEPTANCE and r['scope']==SCOPE and r['next_series']=='0.35.8d.4d.2i' and r['next_target']=='Concurrent construction projects','Scope/next target')
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--ref',default='HEAD');args=p.parse_args()
    ref=git('rev-parse',args.ref+'^{commit}').decode().strip()
    r=parse(git('show',ref+':'+RECORD));verify(ref,r)
    mutations=[
      ('status','BLOCKED'),('series_closed',False),('release','wrong'),('technical_gates','FAIL'),
      ('closure_parent','0'*40),('closure_parent_tree','0'*40),('production_blob','0'*40),
      ('platform_checkout','0'*40),('frozen_path_objects',dict(FROZEN,**{'src/engine.cpp':'0'*40})),
      ('approval',dict(APPROVAL,provenance_accepted=False)),('approval',dict(APPROVAL,scoped_memory_accepted=False)),
      ('approval',dict(APPROVAL,platform_evidence_sha256='0'*64)),('platform_receipt',dict(r['platform_receipt'],audit=dict(r['platform_receipt']['audit'],unity='NOT_RUN'))),
      ('platform_status','NOT_RUN'),('native_ledger_blob','0'*40),('acceptance',dict(ACCEPTANCE,native_tests=588)),
      ('scope',dict(SCOPE,memory='Universal memory bound')),('next_series','wrong')]
    for k,v in mutations:
        bad=copy.deepcopy(r);bad[k]=v
        try: verify(ref,bad)
        except ValueError: print('REJECT',k)
        else: raise AssertionError('Mutation accepted: '+k)
    print('PASS Stage574 formal owner-approved v2h.51 closure 19/19; 2069 frozen inputs; no new licensed execution claimed')
if __name__=='__main__': main()
