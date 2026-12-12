#!/usr/bin/env python3
"""Verify the historical owner-approved v5.32 closure against frozen Git objects.
This is not a second licensed Unity run or cryptographic attestation.
For later source revisions pass --ref <v5.32 closure commit>; do not transfer
historical platform qualification to a changed production candidate.
"""
import argparse, copy, json, re, subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
PARENT='0dbfc87fac6074853fe436eae33f58a3becb212b'
PARENT_TREE='7e6de13261aecfd27cda44808e93730e23a98e96'
BASE='09fe5feb4913307c598809eba082b5ec9b221979'
HARNESS='513b29c018d036d0e9954da3f5044b22c4880adb'
NATIVE='a77301b17c69e87e941afd698bdf76865ac7c58e'
ENGINE='e36e0719507901d230910fd3d0e170deced4ac9e'
RECORD='validation/stage541/series-closure.json'
RECEIPT='validation/stage540/platform-acceptance-record.json'
LEDGER='validation/stage538/native-evidence.json'
CORE=('src','include','tests','Unity','CMakeLists.txt','validation/platform','validation/stage373/foundation-rescue-experiment.cpp','validation/stage471/registry.json')
EXTRA=('Qualify-WindowsUnity-V5.ps1','validation/stage538/FortressV5Smoke.cs')
APPROVAL="I accept the provenance of the licensed Unity execution evidence and the scoped memory qualification. I approve formal closure of the v0.35.8d.4d.2g.5 series. Proceed with v5.32, commit and push the formal closure."
FROZEN={"src":"1fca57fd7cfd1d26a4aa6bf9c212ed6a3067bd52","include":"a0c130383f1bfd73b6d5495ef24034084832645c","tests":"f3aaafef362a9ad8caa231a850db8357f3feec2a","Unity":"0965c255debe423c11aa13d6b00e2eb0bb139da1","CMakeLists.txt":"eec5b8f4c56903e9d49d341594d02c798683e4a5","validation/platform":"a5470f210f0b997fc2e44f01fb8ebf0cafeae8a6","validation/stage373/foundation-rescue-experiment.cpp":"6783bf29b79084667a6fd9d6addbdbfe4ebdbb6a","validation/stage471/registry.json":"1fcfcc4252dedd6f0b3dea97791b20364051d582","Qualify-WindowsUnity-V5.ps1":"32ea912b515519f615631680d381110d03567342","validation/stage538/FortressV5Smoke.cs":"32785bf3d64dd961c6547d0f782868eba84905d3","src/engine.cpp":"e36e0719507901d230910fd3d0e170deced4ac9e","tests/physical_bridge_atomic.cpp":"8ce50e7bf4fd522239dd1a474387adddd96baa66","validation/stage538/native-evidence.json":"da41ad041c6bd640554885252790ef91226def59","validation/stage539/qualification.cpp":"2c775b8d09232bf25a8986136e5ee02b06b8e2ee","validation/stage539/audit-platform-evidence.py":"d1bd3daf3ba7ea721b280ae7f629d8ad364bf32e","validation/stage539/test-audit.py":"1b47dd56bfcf71b1e9ff9a44f1e67b20761495aa","validation/stage540/export-reference.py":"46ac6ec2695a16a626ffb321b5c2a53ce8de5dd3","validation/stage540/audit-offline.py":"c22966edf8c62d199ccd012ddd2af9b6112fe9a7","validation/stage540/platform-acceptance-record.json":"8c428eb6664bb3d14d85de7a8bf01ecd8f7ae3cc",".github/workflows/stage537-qualification.yml":"4b1868594b783216ad4b036d1a6307a38cdcc948",".github/workflows/stage538-qualification.yml":"a7aac4847a380984d846049600f661c2e9b9f92a",".github/workflows/stage539-qualification.yml":"719027c3111c564d4b58daba7c19aac1fdb45383",".github/workflows/stage540-qualification.yml":"4ddec67012acb312a04bf951a3af5ef161d89aa3"}
RUNS={"stage496":48887777422,"stage532":48887777404,"stage533":48894170925,"stage534":48894170809,"stage535":48896511914,"stage536":48896511879,"stage537":48898430349,"stage538":48902270427,"stage539":48903944167,"stage540":48914056901,"stage540_repeat":48914203467}
ACCEPTANCE={"native_workflows":40,"native_tests":589,"retained_replays":433,"managed_replays":433,"native_exports":288,"managed_structures":39,"managed_fields":274,"managed_sustained_ticks":20000,"managed_additional_ticks":10000,"memory_samples":11,"private_growth_bytes":0,"corrected_stage533_537_cases":38,"stage539_installed_dual_cases":2,"frozen_inputs":1560,"feature":223,"abi":1,"save_envelope":171,"journal_ceiling":207}
SCOPE={"structural_model":"Deterministic gameplay-oriented load capacities; not certified physical engineering.","rollback":"Scoped authoritative transaction rollback, not arbitrary whole-tick rollback.","memory":"Owner accepted scoped Windows runtime memory smoke and tested transaction rollback; total rollback memory remains OPEN_SCOPED outside closure.","scale":"Actual maximum-world recovery with tested populations and prepared high-density load fixtures; no general performance SLA or arbitrary-world liveness guarantee.","provenance":"Owner-supplied execution records independently consistency-audited, not signed attestation. Private archive and logs not published."}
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
            require(k not in result,'Duplicate JSON key: '+k);result[k]=v
        return result
    return json.loads(raw,object_pairs_hook=unique)
def tree(ref,*paths):
    result={}
    for row in git('ls-tree','-rz',ref,'--',*paths).split(b'\0'):
        if not row: continue
        meta,name=row.split(b'\t',1)
        mode,kind,blob=meta.decode('ascii').split()
        require(kind=='blob' and mode in ('100644','100755'),'Unexpected frozen object type')
        result[name.decode('utf-8')]=(mode,blob)
    return result
def ancestor(a,b):
    return subprocess.run(['git','-C',str(ROOT),'merge-base','--is-ancestor',a,b],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode==0
def fixtures(ref):
    return {p:b for p,b in tree(ref,'validation').items() if p.endswith(('.initial','.journal','.expected'))}
def verify(ref,r):
    require(r['schema']=='FortressEngine.series-closure.v1' and r['series']=='0.35.8d.4d.2g.5' and r['release']=='0.35.8d.4d.2g.5.32','Release identity')
    require(r['status']=='CLOSED_OWNER_APPROVED' and r['series_closed'] is True and r['technical_gates']=='PASS','Closure state')
    require(r['closure_parent']==PARENT and r['closure_parent_tree']==PARENT_TREE and git('rev-parse',PARENT+'^{tree}').decode().strip()==PARENT_TREE and ancestor(PARENT,ref),'Closure ancestry')
    require(r['approval_candidate']=='0.35.8d.4d.2g.5.31' and r['production_commit']==NATIVE and r['production_blob']==ENGINE and r['frozen_inputs_base']==BASE and r['platform_harness_commit']==HARNESS,'Candidate binding')
    require(r['frozen_path_objects']==FROZEN and all(obj(ref,p)==v and obj(PARENT,p)==v for p,v in FROZEN.items()),'Frozen path object changed')
    require(tree(ref,*CORE)==tree(BASE,*CORE)==tree(NATIVE,*CORE),'Production/core inventory differs from qualified native candidate')
    require(tree(ref,*EXTRA)==tree(HARNESS,*EXTRA),'Managed harness differs')
    f=fixtures(BASE)
    require(len(f)==1299 and sum(p.endswith('.initial') for p in f)==433 and fixtures(ref)==f==fixtures(NATIVE),'Frozen replay inventory differs')
    inputs=tree(BASE,*CORE);inputs.update(f);inputs.update(tree(HARNESS,*EXTRA))
    require(len(inputs)==1560,'Frozen input count')
    # Preserve every existing validation file, not just the platform subset.
    require({p:b for p,b in tree(ref,'validation').items() if not p.startswith('validation/stage541/')}==tree(PARENT,'validation'),'Historical validation changed')
    receipt=parse(git('show',PARENT+':'+RECEIPT))
    require(r['platform_receipt']==receipt,'Platform receipt differs')
    require(receipt['auditExit']==0 and receipt['input_count']==receipt['input_hashes_matched']==1560 and receipt['archive_file_hashes']==17 and receipt['zero_process_exits']==11 and receipt['native_ctest_passed']==589 and receipt['native_replay_passed']==receipt['managed_replay_passed']==433,'Platform receipt inventory')
    require(all(receipt[k]=='PASS_RECORDED' for k in ('windows_native','unity','managed_v5_recovery','memory_smoke')) and receipt['evidence_integrity']=='PASS' and receipt['private_memory_growth_bytes']==0,'Platform status')
    require(receipt['source_blob']==ENGINE and receipt['total_rollback_memory']=='OPEN_SCOPED' and receipt['owner_provenance_accepted'] is False and receipt['series_closed'] is False,'Historical receipt scope')
    for k in ('platformEvidenceSha256','referenceArtifactSha256','frozenReferenceSha256','offlineAuditorSha256'):
        require(re.fullmatch('[0-9a-f]{64}',receipt[k]) is not None,'Malformed evidence digest')
    require(ancestor(HARNESS,receipt['checkout']) and ancestor(receipt['checkout'],PARENT) and tree(receipt['checkout'],*CORE,*EXTRA)==tree(ref,*CORE,*EXTRA) and fixtures(receipt['checkout'])==f,'Licensed checkout mismatch')
    require(r['platform_status']=='WINDOWS_UNITY_PLATFORM_PASS_OWNER_ACCEPTED' and r['platform_harness_version']==receipt['qualifiedHarnessVersion'],'Platform approval binding')
    a=r['approval']
    require(a=={'schema':'FortressEngine.release-approval.v1','decision':'APPROVE_SERIES_CLOSURE','approved_by':'Project owner (explicit conversation approval)','statement':APPROVAL,'provenance_accepted':True,'scoped_memory_accepted':True,'platform_evidence_sha256':receipt['platformEvidenceSha256'],'platform_checkout':receipt['checkout'],'engine_blob':ENGINE},'Owner approval binding')
    ledger=parse(git('show',PARENT+':'+LEDGER))
    require(ledger['productionBlob']==ENGINE and ledger['cumulativeNativeCommit']==NATIVE and len(ledger['cumulativeRuns'])==40 and len({x['id'] for x in ledger['cumulativeRuns']})==40 and all(x['conclusion']=='success' for x in ledger['cumulativeRuns']),'Native evidence inventory')
    require(sum(x['cases'] for x in ledger['recoveryRuns'])==38 and {x['stage']:x['id'] for x in ledger['recoveryRuns']}=={i:RUNS['stage'+str(i)] for i in range(533,538)},'Recovery evidence inventory')
    require(receipt['stage539']['conclusion']=='success' and receipt['stage539']['run']==RUNS['stage539'] and receipt['stage539']['victims']==receipt['stage539']['rescueJobs']==receipt['stage539']['originalCarriers']==2 and receipt['stage539']['recoveredTick']==143 and receipt['stage539']['roots']==[144,145],'Final disaster evidence')
    require(r['acceptance']==ACCEPTANCE and r['qualification_runs']==RUNS and r['scope']==SCOPE and r['next_series']=='0.35.8d.4d.2h' and r['next_target']=='Construction cancellation and deconstruction','Acceptance or scope differs')
    return True
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--ref',default='HEAD');args=p.parse_args()
    ref=git('rev-parse',args.ref+'^{commit}').decode().strip()
    r=parse(git('show',ref+':'+RECORD));verify(ref,r)
    mutations=[
      ('status','BLOCKED'),('release','wrong'),('series_closed',False),('technical_gates','FAIL'),
      ('closure_parent','0'*40),('closure_parent_tree','0'*40),('production_blob','0'*40),
      ('frozen_path_objects',dict(r['frozen_path_objects'],**{'src/engine.cpp':'0'*40})),
      ('approval',dict(r['approval'],provenance_accepted=False)),
      ('approval',dict(r['approval'],scoped_memory_accepted=False)),
      ('approval',dict(r['approval'],platform_evidence_sha256='0'*64)),
      ('platform_receipt',dict(r['platform_receipt'],auditExit=1)),
      ('platform_receipt',dict(r['platform_receipt'],total_rollback_memory='CLOSED')),
      ('platform_status','NOT_RUN'),('acceptance',dict(r['acceptance'],native_tests=588)),
      ('qualification_runs',dict(r['qualification_runs'],stage539=0)),
      ('scope',dict(r['scope'],memory='Universal rollback memory bound'))
    ]
    for k,v in mutations:
        bad=copy.deepcopy(r);bad[k]=v
        try:verify(ref,bad)
        except ValueError:print('REJECT',k)
        else:raise AssertionError('Mutation accepted: '+k)
    print('PASS Stage541 formal v5.32 owner-approved closure 18/18; 1560 frozen inputs, historical validation unchanged; no new licensed execution claimed')
if __name__=='__main__':main()
