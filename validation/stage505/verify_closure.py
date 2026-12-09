import json,subprocess
from pathlib import Path
m=json.loads(Path("validation/stage505/closure.json").read_text())
def blob(path):
    return subprocess.check_output(["git","rev-parse","HEAD:"+path],text=True).strip()
assert blob("src/engine.cpp")==m["engine_blob"]
assert blob("tests/physical_bridge_atomic.cpp")==m["test_blob"]
assert m["baseline"]["stage503"]["exhaustive_faults"]+m["baseline"]["stage503"]["sampled_faults"]==280
assert m["parent_evidence"]["stage504"]["ledger_faults"]==28
assert m["parent_evidence"]["stage496"]["passed"]==m["parent_evidence"]["stage496"]["total"]==589
assert m["fresh_gates"]["licensed_unity"]=="NOT_RUN" and m["fresh_gates"]["closure"]=="NOT_APPROVED"
print("PASS closure manifest consistency and frozen source binding; historical run references are not fresh acceptance")
