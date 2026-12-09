import sys,xml.etree.ElementTree as ET
cases=ET.parse(sys.argv[1]).findall(".//testcase")
expected={"physical_bridge_project_clearance_migrate_tests","physical_bridge_saturated_stair_access_tests"}
assert len(cases)==2 and {x.get("name") for x in cases}==expected
assert all(x.get("status")=="run" and not any(x.find(k) is not None for k in ("failure","error","skipped")) for x in cases)
print("PASS exact migration and stair allocation qualification 2/2")
