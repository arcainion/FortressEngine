"""Synthetic contract fixtures only; never platform execution evidence."""
import copy,json,tempfile,zipfile
from pathlib import Path
from verify_platform import *

def enc(v): return json.dumps(v).encode()
expected={"checkoutCommit":"1"*40,"candidateEngineBlob":"2"*40,"portabilityTestBlob":"3"*40,"baselineCommit":"4"*40}
tests={f"case-{i}" for i in range(589)}
inputs={"src/engine.cpp":sha(b"engine"),"validation/stage471/registry.json":sha(b"registry")}
hashes={k:{v} for k,v in inputs.items()}
s=dict(expected,version=VERSION,status="WINDOWS_UNITY_PLATFORM_PASS",nativeOnly=False,verifyInputsOnly=False,failure=None,feature=221,abi=1,sourceSha256=inputs["src/engine.cpp"],registrySha256=inputs["validation/stage471/registry.json"],dllSha256="a"*64,playerDllSha256="a"*64,manifestSha256=sha(enc(inputs)))
s.update({k:"PASS" for k in GATES})
data={n:b"synthetic" for n in REQUIRED}
data.update({STATUS:enc(s),INPUTS:enc(inputs),RECEIPTS:enc([{"log":n,"exitCode":0} for n in sorted(LOGS)]),JUNIT:("<testsuite>"+"".join(f'<testcase name="{n}" status="run"/>' for n in sorted(tests))+"</testsuite>").encode(),"native-consumer.log":"\n".join(NATIVE).encode(),"foundation-acceptance.log":b"FOUNDATION_DEPENDENT_RESCUE_PASS","unity-build-pass.txt":b"UNITY_WINDOWS_PLAYER_BUILD_PASS","unity-runtime-pass.txt":"\n".join(PROOF).encode(),"unity-runtime.log":("\n".join(list(RUNTIME)+[f"WINDOWS_MEMORY_SAMPLE cycle={i} privateBytes=100000 workingSetBytes=100000" for i in list(range(10,101,10))+[101]])+"\n").encode()})
def index(d): d[INDEX]=enc({"version":VERSION,"files":{n:sha(b) for n,b in d.items() if n!=INDEX}})
index(data)
count=0
def trial(change=None,valid=False,reindex=True):
    global count
    d=copy.deepcopy(data)
    if change: change(d)
    if reindex: index(d)
    try: verify_payload(d,expected,tests,hashes)
    except ValueError: assert not valid
    else: assert valid
    count+=1
def state(d,**changes):
    v=parse(d[STATUS]);v.update(changes);d[STATUS]=enc(v)
trial(valid=True)
trial(lambda d:state(d,status="INPUTS_VERIFIED_UNITY_NOT_RUN",verifyInputsOnly=True))
trial(lambda d:state(d,status="WINDOWS_NATIVE_PASS_UNITY_NOT_RUN",nativeOnly=True))
trial(lambda d:state(d,unityPlayerRuntime="NOT_RUN"))
trial(lambda d:state(d,checkoutCommit="0"*40))
trial(lambda d:state(d,playerDllSha256="b"*64))
trial(lambda d:state(d,manifestSha256="b"*64))
trial(lambda d:state(d,failure="synthetic failure"))
trial(lambda d:d.__setitem__("unity-runtime.log",b"tampered"),reindex=False)
trial(lambda d:d.pop("unity-runtime-pass.txt"))
trial(lambda d:d.__setitem__(RECEIPTS,enc([{"log":n,"exitCode":1} for n in LOGS])))
trial(lambda d:d.__setitem__(JUNIT,d[JUNIT].replace(b'status="run"',b'status="notrun"',1)))
trial(lambda d:d.__setitem__(JUNIT,d[JUNIT].replace(b'case-0"',b'other"',1)))
trial(lambda d:d.__setitem__("native-consumer.log",b"NATIVE_ABI_SMOKE_PASS"))
trial(lambda d:d.__setitem__("unity-runtime.log",d["unity-runtime.log"].replace(b"privateBytes=100000",b"privateBytes=999999999",1).replace(b"cycle=101 privateBytes=100000",b"cycle=101 privateBytes=9999999999")))
trial(lambda d:d.__setitem__("unity-runtime.log",d["unity-runtime.log"].replace(b"cycle=101",b"cycle=102")))
trial(lambda d:d.__setitem__("unity-runtime-pass.txt",b"UNITY_WINDOWS_PLAYER_PASS"))
def wrong_input(d):
    i=parse(d[INPUTS]);i["src/engine.cpp"]="b"*64;d[INPUTS]=enc(i);state(d,manifestSha256=sha(d[INPUTS]),sourceSha256="b"*64)
trial(wrong_input)
with tempfile.TemporaryDirectory() as t:
    p=Path(t)/"bundle.zip"
    with zipfile.ZipFile(p,"w") as z:
        for n,b in data.items():z.writestr(n,b)
    assert read_bundle(p)==data;count+=1
    with zipfile.ZipFile(p,"a") as z:z.writestr("../unsafe",b"x")
    try:read_bundle(p)
    except ValueError:count+=1
    else:raise AssertionError("unsafe path accepted")
print(f"PASS synthetic platform evidence contract {count}/{count}; licensed Unity NOT_RUN")

# Exercise the actual Git binding separately from synthetic payload checks.
# This is source qualification only, not a real platform receipt.
head=git("rev-parse","HEAD").decode().strip()
contract,registered,real_hashes=load_contract({STATUS:enc({"checkoutCommit":head})})
assert len(registered)==589 and len(real_hashes)>=1299
assert contract["checkoutCommit"]==head and contract["candidateEngineBlob"]==git("rev-parse","HEAD:src/engine.cpp").decode().strip()
print(f"PASS real frozen Git input digest contract tests={len(registered)} inputs={len(real_hashes)}; licensed Unity NOT_RUN")
