import json, subprocess
from pathlib import Path
m=json.loads(Path("validation/stage505/closure.json").read_text())
a=m["native_acceptance"];ref=a["qualified_commit"]
def git(*args):return subprocess.check_output(["git",*args],text=True).strip()
assert subprocess.run(["git","merge-base","--is-ancestor",ref,"HEAD"]).returncode==0
for p,h in [("src/engine.cpp",m["engine_blob"]),("tests/physical_bridge_atomic.cpp",m["test_blob"])]:
    assert git("rev-parse","HEAD:"+p)==git("rev-parse",ref+":"+p)==h
# Bind the entire production/managed and retained validation inputs to the
# accepted parent, allowing only harness, report, CI and new verifier changes.
assert subprocess.run(["git","diff","--quiet",ref,"HEAD","--","src","include","tests","CMakeLists.txt","Unity","validation/platform","validation/stage373/foundation-rescue-experiment.cpp","validation/stage471/registry.json"]).returncode==0
def fixtures(r):
    return [x for x in git("ls-tree","-r",r,"--","validation").splitlines() if x.endswith((".initial",".journal",".expected"))]
assert fixtures(ref)==fixtures("HEAD") and len(fixtures(ref))==1299
assert a["workflows_passed"]==a["workflows_total"]==len(set(a["workflow_runs"]))==15
assert a["stage506"]["jobs_passed"]==a["stage506"]["jobs_total"]==7 and a["stage506"]["external_commands"]==2
assert a["stage496"]["passed"]==a["stage496"]["total"]==589 and a["stage496"]["retained_replays"]==433
assert m["fresh_gates"]["licensed_unity"]=="NOT_RUN" and m["fresh_gates"]["closure"]=="NOT_APPROVED"
print("PASS native acceptance source equivalence and historical evidence inventory; licensed Unity NOT_RUN")
