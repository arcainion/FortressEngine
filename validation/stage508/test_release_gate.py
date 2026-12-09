"""Synthetic owner-decision tests, no real approval or platform evidence."""
import copy
from release_gate import *
m=platform.parse(MANIFEST.read_bytes())
verify_release_manifest(m)
receipt={"status":"EVIDENCE_CONSISTENT_OWNER_ACCEPTANCE_REQUIRED","checkout":"a"*40,"bundle_dll_sha256":"b"*64}
digest="c"*64
b=binding(m,receipt,digest)
approval=dict(b,decision="APPROVE_SERIES_CLOSURE",statement=STATEMENT,approved_by="SYNTHETIC TEST ONLY")
count=0
def trial(a=None,r=None,d=digest,valid=False,ready=False):
    global count
    try:result=decide(m,receipt if r is None else r,d,a)
    except ValueError:assert not valid
    else:
        assert valid
        assert result["closure_committed"] is False
        assert result["status"]==("READY_FOR_OWNER_AUTHORIZED_CLOSURE_COMMIT" if ready else "AWAITING_EXPLICIT_OWNER_APPROVAL")
    count+=1
trial(valid=True)
trial(approval,valid=True,ready=True)
for k in b:
    a=dict(approval);a[k]="wrong"
    trial(a)
trial(dict(approval,approved_by=" "))
trial(dict(approval,decision="WAIVE_UNITY"))
trial(dict(approval,statement=""))
trial(dict(approval,extra=True))
trial({k:v for k,v in approval.items() if k!="approved_by"})
trial(approval,r=dict(receipt,status="INPUTS_VERIFIED_UNITY_NOT_RUN"))
trial(approval,d="d"*64)
print(f"PASS synthetic release decision contract {count}/{count}; no real platform receipt or owner approval")
