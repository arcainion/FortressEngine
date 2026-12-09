"""Review/closure gate; no Git mutation, waiver, signing or self-approval.

A consistent bundle is not independent proof of licensed host execution.
The operator must obtain a separate, genuine project-owner approval.
"""
import argparse, hashlib, io, json, sys, zipfile
from pathlib import Path
import xml.etree.ElementTree as ET
import subprocess
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"stage507"))
import verify_platform as platform

ROOT=platform.ROOT
MANIFEST=ROOT/"validation/stage505/closure.json"
SCHEMA="FortressEngine.release-approval.v1"
STATEMENT="I accept the provenance of this licensed Unity execution evidence and approve formal closure of the v0.35.8d.4d.2g.4 series."
MAX_BYTES=512*1024*1024
def require(ok,msg):
    if not ok: raise ValueError(msg)
def sha(b): return hashlib.sha256(b).hexdigest()
def binding(m,receipt,bundle_sha):
    require(receipt.get("status")=="EVIDENCE_CONSISTENT_OWNER_ACCEPTANCE_REQUIRED","platform evidence not verified")
    require(platform.hashval(bundle_sha),"invalid bundle digest")
    require(isinstance(receipt.get("checkout"),str) and len(receipt["checkout"])==40 and all(c in "0123456789abcdef" for c in receipt["checkout"]),"invalid platform checkout")
    require(platform.hashval(receipt.get("bundle_dll_sha256")),"invalid player DLL digest")
    return {"schema":SCHEMA,"series":m["series"],"candidate":m["candidate"],
            "qualified_native_commit":m["refreshed_acceptance"]["qualified_commit"],
            "engine_blob":m["engine_blob"],"test_blob":m["test_blob"],
            "harness_blob":m["platform_contract"]["harness_blob"],
            "platform_checkout":receipt["checkout"],"bundle_sha256":bundle_sha.lower(),
            "player_dll_sha256":receipt["bundle_dll_sha256"]}
def decide(m,receipt,bundle_sha,approval=None):
    expected=binding(m,receipt,bundle_sha)
    result={"status":"AWAITING_EXPLICIT_OWNER_APPROVAL","binding":expected,"platform":receipt,
            "statement_to_review":STATEMENT,"closure_committed":False}
    if approval is None:return result
    require(isinstance(approval,dict),"approval is not an object")
    require(set(approval)==set(expected)|{"decision","statement","approved_by"},"wrong approval schema")
    for k,v in expected.items():require(approval[k]==v,"approval binding mismatch: "+k)
    require(approval["decision"]=="APPROVE_SERIES_CLOSURE" and approval["statement"]==STATEMENT,"missing explicit closure approval")
    owner=approval["approved_by"]
    require(isinstance(owner,str) and bool(owner.strip()) and len(owner)<=256,"missing owner identity")
    require(owner.strip().upper() not in {"REPLACE_ME","PENDING","NOT_APPROVED"},"placeholder owner identity")
    result.update(status="READY_FOR_OWNER_AUTHORIZED_CLOSURE_COMMIT",approved_by=owner)
    return result
def verify_release_manifest(m):
    a=m["native_acceptance"];r=m["refreshed_acceptance"];p=m["platform_contract"]
    require(a["workflows_passed"]==a["workflows_total"]==15,"native workflow inventory")
    require(r["stage507"]["status"]=="PASS" and r["stage507"]["synthetic_cases"]==20 and r["stage507"]["input_digests"]==1557,"missing refreshed contract")
    require(r["stage496"]["native_tests"]==589 and r["stage496"]["retained_replays"]==433 and r["stage496"]["exports"]==284,"missing native acceptance")
    require(r["stage506"]["status"]=="PASS" and r["stage497"]["status"]=="PASS_PREFLIGHT_ONLY","missing refreshed targeted/preflight acceptance")
    require(p["harness_version"]==platform.VERSION and p["owner_approval_required"] is True and p["waiver_supported"] is False,"platform contract mismatch")
    require(m["fresh_gates"]["licensed_unity"]=="NOT_RUN" and m["fresh_gates"]["closure"]=="NOT_APPROVED","unexpected committed closure state")
    head=platform.git("rev-parse","HEAD").decode().strip()
    require(subprocess.run(["git","-C",str(ROOT),"merge-base","--is-ancestor",r["qualified_commit"],head]).returncode==0,"native closure source is not ancestor")
    actual=platform.tree(head)
    require(actual==platform.tree(r["qualified_commit"])==platform.tree(a["qualified_commit"])==platform.tree(r["source_equivalent_commit"]),"native/managed/fixture inputs changed")
    require(len(actual)==1557 and actual["src/engine.cpp"]==m["engine_blob"] and actual["tests/physical_bridge_atomic.cpp"]==m["test_blob"],"wrong native input inventory or source binding")
    # A committed tree is not sufficient if the executing checkout is dirty.
    # Guard tracked inputs and qualification scripts; evidence may be untracked.
    guarded=(*platform.SCOPES,"Qualify-WindowsUnity-Current.ps1","validation/stage505","validation/stage507","validation/stage508")
    require(subprocess.run(["git","-C",str(ROOT),"diff","--quiet","HEAD","--",*guarded]).returncode==0,"dirty qualification inputs")
    require(subprocess.run(["git","-C",str(ROOT),"diff","--quiet","HEAD","--","validation",":(exclude)validation/stage505/**",":(exclude)validation/stage507/**",":(exclude)validation/stage508/**"]).returncode==0,"dirty retained validation inputs")
    for n in platform.git("ls-files","--others","--exclude-standard","-z","--",*platform.SCOPES,"validation").split(b"\0"):
        if not n:continue
        name=n.decode()
        require(not(any(name==q or name.startswith(q+"/") for q in platform.SCOPES) or name.endswith((".initial",".journal",".expected"))),"untracked production or fixture input: "+name)
    require(platform.git("rev-parse","HEAD:Qualify-WindowsUnity-Current.ps1").decode().strip()==p["harness_blob"],"harness blob changed")
def verify_bundle(path):
    # Read a bounded snapshot once. Verification and approval digest refer
    # to the identical compressed bytes, not two separate file opens.
    with open(path,"rb") as f: b=f.read(MAX_BYTES+1)
    require(len(b)<=MAX_BYTES,"compressed bundle exceeds size cap")
    with zipfile.ZipFile(io.BytesIO(b)) as z:
        entries=z.infolist()
        require(len(entries)==len(platform.REQUIRED) and {x.filename for x in entries}==platform.REQUIRED,"unexpected, missing or duplicate entries")
        require(sum(x.file_size for x in entries)<=MAX_BYTES,"uncompressed bundle exceeds size cap")
        data={x.filename:z.read(x) for x in entries}
    receipt=platform.verify_payload(data,*platform.load_contract(data))
    return receipt,sha(b)
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--bundle",type=Path)
    ap.add_argument("--approval",type=Path,help="separate explicit owner approval JSON")
    args=ap.parse_args()
    m=platform.parse(MANIFEST.read_bytes());verify_release_manifest(m)
    if args.bundle is None:
        require(args.approval is None,"approval without verified bundle")
        print(json.dumps({"status":"BLOCKED_LICENSED_UNITY_EVIDENCE_REQUIRED","candidate":m["candidate"],"native":"PASS","licensed_unity":"NOT_RUN","closure":"NOT_APPROVED"},indent=2))
        return 2
    receipt,digest=verify_bundle(args.bundle)
    approval=platform.parse(args.approval.read_bytes()) if args.approval else None
    result=decide(m,receipt,digest,approval)
    print(json.dumps(result,indent=2))
    return 0 if approval is not None else 3
if __name__=="__main__":
    try:sys.exit(main())
    except (ValueError,KeyError,TypeError,IndexError,OSError,zipfile.BadZipFile,ET.ParseError,subprocess.CalledProcessError) as e:
        print("REJECT closure:",e,file=sys.stderr);sys.exit(1)
