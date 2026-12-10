"""Check the committed owner-authorized closure against the frozen release inputs.

This verifies the recorded binding and provenance contract, not a second
licensed execution or authentication of the owner's identity. The original
host ZIP remains private and is not required for public CI.
"""
import copy,json,sys,subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/"validation/stage508"))
import release_gate as gate
p=gate.platform
r=p.parse((ROOT/"validation/stage510/series-closure.json").read_bytes())
m=p.parse(gate.MANIFEST.read_bytes())
def need(ok,msg):
    if not ok:raise ValueError(msg)
def blob(path):return p.git("rev-parse","HEAD:"+path).decode().strip()
def verify(record):
    need(record["schema"]=="FortressEngine.series-closure.v1" and record["series"]==m["series"] and record["release"]=="0.35.8d.4d.2g.4.105","wrong series or release")
    need(record["status"]=="CLOSED_OWNER_APPROVED" and record["platform_status"]=="WINDOWS_UNITY_PLATFORM_PASS","closure/platform status")
    need(record["approval_candidate"]==m["candidate"] and record["platform_harness_version"]==p.VERSION,"candidate/harness mismatch")
    need(record["accepted_native_commit"]==m["native_acceptance"]["qualified_commit"] and record["consolidated_native_commit"]==m["refreshed_acceptance"]["qualified_commit"],"native commit binding")
    need(blob("validation/stage505/closure.json")==record["historical_contract_blob"],"historical contract changed")
    need(blob("validation/stage507/verify_platform.py")==record["platform_verifier_blob"] and blob("validation/stage508/release_gate.py")==record["release_gate_blob"],"historical verifier changed")
    a=record["approval"];receipt=record["platform_receipt"];ref=record["evidence_reference"]
    need(record["closure_parent"]==receipt["checkout"]==ref["checkout"],"checkout binding")
    head=p.git("rev-parse","HEAD").decode().strip()
    need(subprocess.run(["git","-C",str(ROOT),"merge-base","--is-ancestor",record["closure_parent"],head]).returncode==0,"qualified checkout not ancestor")
    gate.verify_release_manifest(m)
    need(p.tree(head)==p.tree(record["closure_parent"]),"qualified platform tree differs")
    need(gate.decide(m,receipt,a["bundle_sha256"],a)["status"]=="READY_FOR_OWNER_AUTHORIZED_CLOSURE_COMMIT","approval rejected")
    need(ref["verified_input_count"]==1557 and ref["byte_identical_preflight_inputs"]+ref["line_ending_only_inputs"]==1557 and ref["retained_fixture_files"]==1299,"wrong input evidence counts")
    need(ref["verified_bundle_index_entries"]==17 and ref["process_exit_receipts"]==11 and p.hashval(ref["artifact_sha256"]),"wrong evidence inventory")
    need(receipt["native_tests"]==589 and receipt["retained_replays"]==433 and receipt["memory_samples"]==11 and receipt["private_growth_bytes"]==0,"wrong platform result")
    q=record["acceptance"]
    need(q=={"native_workflows":15,"native_tests":589,"native_exports":284,"retained_replays":433,"managed_replays":433,"managed_structures":39,"managed_fields":274,"managed_sustained_ticks":20000,"managed_additional_ticks":10000,"memory_samples":11,"private_growth_bytes":0,"stage508_cases":26,"feature":221,"abi":1},"wrong acceptance inventory")
    need(record["qualification_runs"]=={"stage496":48416708616,"stage506":48421688840,"stage507":48421688857,"stage508":48421990503,"stage509":48474256528},"wrong workflow references")
    return True
if __name__=="__main__":
    assert verify(r)
    mutations=[
        ("status","BLOCKED"),
        ("release","wrong"),
        ("platform_status","NOT_RUN"),
        ("closure_parent","0"*40),
        ("historical_contract_blob","0"*40),
        ("platform_verifier_blob","0"*40),
        ("accepted_native_commit","0"*40),
        ("approval",dict(r["approval"],decision="WAIVE_UNITY")),
        ("approval",dict(r["approval"],player_dll_sha256="0"*64)),
        ("platform_receipt",dict(r["platform_receipt"],private_growth_bytes=1)),
        ("evidence_reference",dict(r["evidence_reference"],verified_input_count=1556)),
        ("acceptance",dict(r["acceptance"],native_tests=588)),
    ]
    for key,val in mutations:
        wrong=copy.deepcopy(r);wrong[key]=val
        try:verify(wrong)
        except ValueError:pass
        else:raise AssertionError("mutation accepted: "+key)
    print("PASS formal owner-approved series closure binding 13/13; frozen native/platform inputs unchanged")
