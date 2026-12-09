import sys,xml.etree.ElementTree as ET
cases=ET.parse(sys.argv[1]).findall(".//testcase")
expected={"physical_bridge_project_clearance_migrate_tests","physical_bridge_saturated_stair_access_tests"}
assert len(cases)==2 and {x.get("name") for x in cases}==expected
assert all(x.get("status")=="run" and not any(x.find(k) is not None for k in ("failure","error","skipped")) for x in cases)
outputs="\n".join(x.text or "" for c in cases for x in c.findall("system-out"))
import re
m=re.search(r"STAIR_TRANSACTION_PROFILE calls=(\d+) requested_bytes=(\d+) elapsed_us=(\d+) cells=(\d+) workers=(\d+)",outputs)
assert m and int(m.group(1))>0 and int(m.group(2))>0 and int(m.group(4))>0
f=re.search(r"stair publication allocation rejections=(\d+) unchanged and retry PASS; equivalent_success=(\d+) sites=(\d+)",outputs)
assert f and int(f.group(1))>0 and int(f.group(1))+int(f.group(2))==int(f.group(3))==int(m.group(1))
stair=next(c for c in cases if c.get("name")=="physical_bridge_saturated_stair_access_tests")
stair_output="\n".join(x.text or "" for x in stair.findall("system-out"))
guard="STAIR_REJECTION_PROFILE user_owned=6 empty=1 allocations=0 unchanged and audit PASS"
assert guard in stair_output
print("PASS exact migration and stair allocation qualification 2/2",m.group(0),f.group(0),guard)
