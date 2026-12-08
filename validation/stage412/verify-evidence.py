#!/usr/bin/env python3
"""Validate frozen inputs and selected execution records. Does not run native tests."""
import hashlib, json, xml.etree.ElementTree as ET
from pathlib import Path
root=Path(__file__).resolve().parents[2]; stage=root/'validation/stage412'
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
m=json.loads((stage/'freeze-manifest.json').read_text()); r=json.loads((stage/'registry.json').read_text())
assert m['release']=='0.35.8d.4d.2g.4.7' and len(m['inputs'])==1192
assert all(sha(root/p)==h for p,h in m['inputs'].items()), 'Frozen input hash mismatch'
assert sha(stage/'registry.json')==m['registry_sha256']
expected=[n for group in r.values() for n in group]; assert len(expected)==len(set(expected))==417
passed=set()
for report, count in [('bridge-tests-final.xml',27),('linked.xml',52),('integrated.xml',11)]:
    cases=ET.parse(stage/report).findall('.//testcase')
    assert len(cases)==count and all(c.attrib.get('status')=='run' and all(c.find(t) is None for t in ('failure','error','skipped')) for c in cases),report
    names=[c.attrib['name'] for c in cases]; assert len(names)==len(set(names)) and not passed.intersection(names),report
    passed.update(names)
assert passed<=set(expected) and len(passed)==90
assert passed==set((stage/'fresh-passed-tests.txt').read_text().splitlines())
assert set(expected)-passed==set((stage/'outstanding-tests.txt').read_text().splitlines())
fixtures={p.removeprefix('validation/') for p in m['inputs'] if p.endswith('.initial')}
lines=(stage/'native-replay-final.log').read_text().splitlines(); actual=[s[5:] for s in lines if s.startswith('PASS ')]
assert len(actual)==len(set(actual))==len(fixtures)==320 and set(actual)==fixtures
assert 'RETAINED_REPLAY_PASS 320/320' in lines and 'ALL_NATIVE_EXPORTS_PASS 237' in lines
for f in ('build.exit','bridge-build.exit','bridge-tests.exit','linked-build.exit','linked.exit','integrated-build.exit','integrated.exit','native-replay-final.exit'):
    assert (stage/f).read_text().strip()=='0',f
assert '14/14 synthetic audit cases passed.' in (stage/'platform-auditor-selftest.log').read_text()
print(f'FROZEN_INPUTS_PASS {len(m["inputs"])}; NATIVE_CTEST_PASS {len(passed)}/{len(expected)}; OUTSTANDING {len(expected)-len(passed)}; REPLAY_PASS {len(actual)}/{len(fixtures)}')
print('Records verified; Windows/Unity not executed in this increment.')
