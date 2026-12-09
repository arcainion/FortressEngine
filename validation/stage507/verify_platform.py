"""Offline consistency verifier for a real harness platform-evidence.zip.

Hashes bind files to the receipt, not to a trusted remote execution identity.
Only the project owner can accept the provenance of a returned bundle.
"""
import hashlib, json, re, subprocess, sys, zipfile
from pathlib import Path
import xml.etree.ElementTree as ET

ROOT=Path(__file__).resolve().parents[2]
VERSION="0.35.8d.4d.2g.4.103"
STATUS="qualification-status.json"
INDEX="evidence-sha256.json"
INPUTS="current-input-sha256.json"
RECEIPTS="process-exits.json"
JUNIT="native-ctest.xml"
LOGS={"cmake-version.log","configure.log","native-preflight-build.log","portability-preflight-build.log","build.log","native-ctest.log","native-consumer.log","foundation-acceptance.log","unity-create.log","unity-build.log","unity-runtime.log"}
REQUIRED={STATUS,INDEX,INPUTS,RECEIPTS,JUNIT,"unity-build-pass.txt","unity-runtime-pass.txt"}|LOGS
GATES=("nativeBuild","ctest","nativeAbiAndReplay","foundationRecovery","unityPlayerBuild","unityPlayerRuntime","memorySmoke","frozenInputsBefore","frozenInputsAfter")
NATIVE=("ALL_NATIVE_EXPORTS_PASS 284","NATIVE_ABI_SMOKE_PASS","CONTINUOUS_SIMULATION_PASS 10000 ticks","RETAINED_REPLAY_PASS 433/433")
RUNTIME=("MANAGED_LAYOUT_PASS 39 structures 274 fields","UNITY_LIFECYCLE_PASS","MANAGED_GUARD_SNAPSHOT_PASS","MANAGED_ROUTE_HISTORY_PASS","MANAGED_STRUCTURAL_THERMAL_PASS","MANAGED_STRUCTURAL_PHASES_PASS","MANAGED_STRUCTURAL_MAGMA_PASS","MANAGED_STRUCTURAL_STRENGTH_PASS","MANAGED_ITEM_ENTHALPY_PASS","MANAGED_BASALT_RECOVERY_PASS","MANAGED_BASALT_PROVENANCE_PASS","MANAGED_FAIR_THERMAL_EGRESS_PASS","MANAGED_SHARED_THERMAL_EGRESS_PASS","MANAGED_RESUMABLE_THERMAL_EGRESS_PASS","MANAGED_RETAINED_REPLAY_PASS 433/433","MANAGED_SUSTAINED_PASS 20000 ticks","MANAGED_CONTINUOUS_PASS 10000 additional ticks","WINDOWS_MEMORY_SMOKE_PASS samples=11","UNITY_WINDOWS_PLAYER_PASS")
PROOF=("UNITY_WINDOWS_PLAYER_PASS","memory_smoke=PASS","coupled_heat=PASS","coupled_phases=PASS","coupled_magma=PASS","coupled_strength=PASS","item_enthalpy=PASS","basalt_recovery=PASS","basalt_provenance=PASS","fair_thermal_egress=PASS","shared_thermal_egress=PASS")
SCOPES=("src","include","tests","CMakeLists.txt","Unity","validation/platform","validation/stage373/foundation-rescue-experiment.cpp","validation/stage471/registry.json")
def req(ok,msg):
    if not ok: raise ValueError(msg)
def sha(b): return hashlib.sha256(b).hexdigest()
def hashval(v): return isinstance(v,str) and re.fullmatch(r"[0-9a-fA-F]{64}",v) is not None
def decode(b):
    if b.startswith((b"\xff\xfe",b"\xfe\xff")): return b.decode("utf-16")
    return b.decode("utf-8-sig")
def parse(b):
    def pairs(items):
        d={}
        for k,v in items:
            req(k not in d,"duplicate JSON key "+k);d[k]=v
        return d
    return json.loads(decode(b),object_pairs_hook=pairs)
def read_bundle(path):
    with zipfile.ZipFile(path) as z:
        entries=z.infolist()
        req(len(entries)==len(REQUIRED) and {x.filename for x in entries}==REQUIRED,"unexpected, missing or duplicate bundle entries")
        req(sum(x.file_size for x in entries)<=512*1024*1024,"bundle too large")
        return {x.filename:z.read(x) for x in entries}
def markers(data,name,required):
    t=decode(data[name])
    for mark in required: req(mark in t,"missing "+name+" marker "+mark)
def verify_payload(data, expected, tests, input_hashes):
    req(set(data)==REQUIRED,"incomplete evidence payload")
    idx=parse(data[INDEX]);req(idx["version"]==VERSION,"wrong index version")
    req(set(idx["files"])==REQUIRED-{INDEX},"incomplete hash inventory")
    for n,h in idx["files"].items(): req(hashval(h) and sha(data[n])==h.lower(),"evidence digest mismatch: "+n)
    s=parse(data[STATUS])
    for k,v in expected.items(): req(s.get(k)==v,"wrong source/status binding: "+k)
    req(s.get("version")==VERSION and s.get("status")=="WINDOWS_UNITY_PLATFORM_PASS","not a full Unity acceptance receipt")
    req(s.get("nativeOnly") is False and s.get("verifyInputsOnly") is False and s.get("failure") is None,"non-full or failed harness")
    req(type(s.get("feature")) is int and s["feature"]==221 and type(s.get("abi")) is int and s["abi"]==1,"wrong feature/ABI")
    for k in GATES: req(s.get(k)=="PASS","gate not passed: "+k)
    for k in ("sourceSha256","dllSha256","playerDllSha256","manifestSha256","registrySha256"): req(hashval(s.get(k)),"invalid hash "+k)
    req(s["dllSha256"].lower()==s["playerDllSha256"].lower(),"player DLL differs")
    req(s["manifestSha256"].lower()==sha(data[INPUTS]),"input manifest hash mismatch")
    inputs=parse(data[INPUTS]);req(set(inputs)==set(input_hashes),"frozen input inventory differs")
    for n,h in inputs.items(): req(hashval(h) and h.lower() in input_hashes[n],"frozen input digest mismatch: "+n)
    req(inputs["src/engine.cpp"].lower()==s["sourceSha256"].lower(),"source digest mismatch")
    req(inputs["validation/stage471/registry.json"].lower()==s["registrySha256"].lower(),"registry digest mismatch")
    receipts=parse(data[RECEIPTS]);req(isinstance(receipts,list) and len(receipts)==len(LOGS),"wrong process receipt count")
    req({r["log"] for r in receipts}==LOGS and all(type(r["exitCode"]) is int and r["exitCode"]==0 for r in receipts),"missing or failed process receipt")
    cases=ET.fromstring(decode(data[JUNIT]).lstrip("\ufeff")).findall(".//testcase")
    req(len(cases)==589 and len(tests)==589 and {c.get("name") for c in cases}==tests,"wrong native CTest inventory")
    req(all(c.get("status")=="run" and not any(c.find(k) is not None for k in ("failure","error","skipped")) for c in cases),"native CTest did not pass")
    markers(data,"native-consumer.log",NATIVE)
    markers(data,"foundation-acceptance.log",("FOUNDATION_DEPENDENT_RESCUE_PASS",))
    markers(data,"unity-build-pass.txt",("UNITY_WINDOWS_PLAYER_BUILD_PASS",))
    markers(data,"unity-runtime.log",RUNTIME);markers(data,"unity-runtime-pass.txt",PROOF)
    samples=re.findall(r"^WINDOWS_MEMORY_SAMPLE cycle=(\d+) privateBytes=(\d+) workingSetBytes=(\d+)\s*$",decode(data["unity-runtime.log"]),re.M)
    req([int(x[0]) for x in samples]==list(range(10,101,10))+[101],"invalid memory sample inventory")
    req(all(int(p)>0 and int(w)>0 for _,p,w in samples),"invalid memory sample")
    private=[int(p) for _,p,_ in samples]
    req(max(private)-private[0]<=64*1024**2,"private memory growth exceeded 64 MiB")
    return {"status":"EVIDENCE_CONSISTENT_OWNER_ACCEPTANCE_REQUIRED","checkout":s["checkoutCommit"],"native_tests":589,"retained_replays":433,"memory_samples":len(samples),"private_growth_bytes":max(private)-private[0],"bundle_dll_sha256":s["dllSha256"].lower()}
def git(*args):
    return subprocess.check_output(["git","-C",str(ROOT),*args])
def tree(ref):
    rows=git("ls-tree","-r","-z",ref,"--",*SCOPES,"validation").split(b"\0")
    out={}
    for row in rows:
        if not row: continue
        info,name=row.split(b"\t",1);_,kind,oid=info.decode().split()
        n=name.decode()
        if kind=="blob" and (any(n==p or n.startswith(p+"/") for p in SCOPES) or n.endswith((".initial",".journal",".expected"))):
            out[n]=oid
    return out
def load_contract(data):
    m=json.loads((ROOT/"validation/stage505/closure.json").read_text())
    s=parse(data[STATUS]);checkout=s.get("checkoutCommit")
    req(isinstance(checkout,str) and re.fullmatch(r"[0-9a-f]{40}",checkout),"invalid checkout commit")
    accepted=m["native_acceptance"]["qualified_commit"]
    req(subprocess.run(["git","-C",str(ROOT),"merge-base","--is-ancestor",accepted,checkout]).returncode==0,"checkout not descended from native acceptance")
    baseline=tree(accepted);actual=tree(checkout)
    req(actual==baseline,"qualified production/managed/fixture tree differs")
    req(actual["src/engine.cpp"]==m["engine_blob"] and actual["tests/physical_bridge_atomic.cpp"]==m["test_blob"],"wrong qualified source blobs")
    req(sum(n.endswith(".initial") for n in actual)==433 and sum(n.endswith((".initial",".journal",".expected")) for n in actual)==1299,"wrong retained fixture inventory")
    req(git("rev-parse",checkout+":Qualify-WindowsUnity-Current.ps1")==git("rev-parse","HEAD:Qualify-WindowsUnity-Current.ps1"),"wrong harness revision")
    registry=git("show",checkout+":validation/stage471/registry.json")
    tests={n for group in json.loads(registry).values() for n in group}
    # Read each exact Git blob through a single bounded streaming batch.
    # Windows Git may materialize text with CRLF; binary fixtures stay exact.
    hashes={}
    with subprocess.Popen(["git","-C",str(ROOT),"cat-file","--batch"],stdin=subprocess.PIPE,stdout=subprocess.PIPE) as proc:
        for n,oid in actual.items():
            proc.stdin.write((oid+"\n").encode());proc.stdin.flush()
            head=proc.stdout.readline().decode().split()
            req(len(head)==3 and head[0]==oid and head[1]=="blob","missing input blob "+n)
            b=proc.stdout.read(int(head[2]));req(proc.stdout.read(1)==b"\n","truncated input blob")
            allowed={sha(b)}
            if not n.endswith((".initial",".journal",".expected")) and b"\0" not in b:
                allowed.add(sha(b.replace(b"\r\n",b"\n").replace(b"\n",b"\r\n")))
            hashes[n]=allowed
        proc.stdin.close();req(proc.wait()==0,"git batch failed")
    expected={"checkoutCommit":checkout,"candidateEngineBlob":m["engine_blob"],"portabilityTestBlob":m["test_blob"],"baselineCommit":"8b5dc271a1a0155b12d21b03d0838b34571b13c0"}
    return expected,tests,hashes
if __name__=="__main__":
    try:
        data=read_bundle(sys.argv[1])
        result=verify_payload(data,*load_contract(data))
        print(json.dumps(result,indent=2))
    except (ValueError,KeyError,TypeError,IndexError,OSError,zipfile.BadZipFile,ET.ParseError,subprocess.CalledProcessError) as e:
        print("REJECT platform evidence:",e,file=sys.stderr);sys.exit(1)
