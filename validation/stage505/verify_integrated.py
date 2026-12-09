"""Validate passing CTest status and complete verbose evidence independently.

JUnit system-out may truncate late successful-test output. Never substitute
a marker in a console log for the executable's passing JUnit status.
"""
import re, sys, xml.etree.ElementTree as ET
from pathlib import Path

def require(ok, message):
    if not ok:
        raise ValueError(message)

def verify(xml, log):
    cases = ET.parse(xml).findall(".//testcase")
    require(len(cases)==1 and cases[0].get("name")=="physical_bridge_saturated_stair_access_tests", "wrong CTest selection")
    c=cases[0]
    require(c.get("status")=="run" and not any(c.find(k) is not None for k in ("failure","error","skipped")), "CTest did not pass")
    # Match only lines emitted by the selected CTest test, not echoed shell
    # commands or the verifier itself. One selected case means one test ID.
    s=Path(log).read_text(encoding="utf-8-sig")
    lines=[]
    for line in s.splitlines():
        m=re.fullmatch(r"\s*(\d+): (.*)",line)
        if m:
            lines.append((m.group(1),m.group(2)))
    require(bool(lines) and len({i for i,_ in lines})==1,"missing or mixed test output")
    payload="\n".join(t for _,t in lines)
    def one(pattern):
        matches=list(re.finditer(pattern,payload,re.M))
        require(len(matches)==1,"missing or duplicated evidence: "+pattern)
        return matches[0]
    a=one(r"^STAIR_INTEGRATED_ADMISSION elapsed=181 warm=PASS cold=PASS fault_retry=PASS journal_silent=PASS$")
    b=one(r"^STAIR_EXTERNAL_SUFFIX elapsed=200 commands=2 ordered_intent=PASS$")
    p=one(r"^STAIR_PAUSED_REPLAY endpoint_rejection=PASS interior_api=PASS checkpoint=PASS$")
    d=one(r"^saturated bottom-up physical access PASS ticks=(\d+)$")
    e=one(r"^STAIR_INTEGRATED_REPLAY elapsed=(\d+) suffix_commands=(\d+) original_and_recovered=PASS$")
    require(a.start()<b.start()<p.start()<d.start()<e.start(),"out-of-order evidence")
    require(int(d.group(1))==int(e.group(1))>200 and int(e.group(2))>=2,"inconsistent recovery ticks or empty suffix")
    print(f"PASS integrated saturated stair admission and recovered suffix replay ticks={e.group(1)} commands={e.group(2)}")
if __name__=="__main__":
    verify(sys.argv[1],sys.argv[2])
