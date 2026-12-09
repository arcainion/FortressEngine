import sys,re,xml.etree.ElementTree as ET
cases=ET.parse(sys.argv[1]).findall(".//testcase")
assert len(cases)==1 and cases[0].get("name")=="physical_bridge_saturated_stair_access_tests"
c=cases[0];assert c.get("status")=="run" and not any(c.find(k) is not None for k in ("failure","error","skipped"))
s="\n".join(x.text or "" for x in c.findall("system-out"))
assert "STAIR_INTEGRATED_ADMISSION elapsed=181 warm=PASS cold=PASS fault_retry=PASS journal_silent=PASS" in s
assert re.search(r"STAIR_INTEGRATED_REPLAY elapsed=\d+ suffix_commands=\d+ original_and_recovered=PASS",s)
assert re.search(r"saturated bottom-up physical access PASS ticks=\d+",s)
print("PASS integrated saturated stair admission and recovered suffix replay")
