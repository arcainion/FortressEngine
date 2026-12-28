"""Fail-closed validation of complete CTest receipts against frozen inventory."""
import argparse,json,pathlib,xml.etree.ElementTree as ET
p=argparse.ArgumentParser()
p.add_argument("shard",type=int)
p.add_argument("inventory")
p.add_argument("junit",nargs="?")
a=p.parse_args()
groups=json.loads((pathlib.Path(__file__).resolve().parents[1]/"stage476"/"linux-groups.json").read_text())
flat=[n for g in groups for n in g["names"]]
assert len(flat)==len(set(flat)), "duplicate manifest names"
group=groups[a.shard]
actual=json.loads(pathlib.Path(a.inventory).read_text(encoding="utf-8-sig"))["tests"]
assert len(actual)==len(flat) and {t["name"] for t in actual}==set(flat), f"registration mismatch: missing={sorted(set(flat)-{t['name'] for t in actual})}, extra={sorted({t['name'] for t in actual}-set(flat))}"
expected=set(group["names"])
# CTest omits command for unbuilt targets; validate selected built targets.
assert {pathlib.PureWindowsPath(t["command"][0]).stem for t in actual if t["name"] in expected}==set(group["targets"])
if a.junit:
    cases=ET.parse(a.junit).findall(".//testcase")
    assert len(cases)==len(expected) and {c.get("name") for c in cases}==expected
    assert all(c.get("status")=="run" and not any(c.find(k) is not None for k in ("failure","error","skipped")) for c in cases)
    print(f"PASS Windows native shard {a.shard}: {len(cases)}/{len(expected)}")
else:
    import re
    print("|".join(re.escape(n) for n in sorted(expected)))
