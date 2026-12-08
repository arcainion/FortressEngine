#!/usr/bin/env python3
"""Check frozen v4.8 inputs and recorded evidence, not new native execution."""
import hashlib,json,xml.etree.ElementTree as ET
from pathlib import Path
root=Path(__file__).resolve().parents[2];stage=root/'validation/stage413'
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
m=json.loads((stage/'freeze-manifest.json').read_text());r=json.loads((stage/'registry.json').read_text());g=json.loads((stage/'release-gates.json').read_text())
assert m['release']==g['version']=='0.35.8d.4d.2g.4.8' and len(m['inputs'])==1202
paths={root/'CMakeLists.txt',root/'validation/stage373/foundation-rescue-experiment.cpp',root/'validation/stage409/salvage-input.checkpoint'}
for d in ('src','include','tests','validation/platform','Unity'):paths.update(p for p in (root/d).rglob('*') if p.is_file())
paths.update(p for p in (root/'validation').rglob('*') if p.is_file() and p.suffix in ('.initial','.journal','.expected'))
assert {p.relative_to(root).as_posix() for p in paths}==set(m['inputs'])
assert all(sha(root/p)==h for p,h in m['inputs'].items()),'Frozen input hash mismatch'
assert sha(stage/'registry.json')==m['registry_sha256']
expected=[n for group in r.values() for n in group];assert len(expected)==len(set(expected))==420
cases=ET.parse(stage/'native-tests.xml').findall('.//testcase');assert len(cases)==93 and all(c.attrib.get('status')=='run' and all(c.find(t) is None for t in ('failure','error','skipped')) for c in cases)
passed={c.attrib['name'] for c in cases};assert len(passed)==93 and passed<=set(expected)
assert passed==set((stage/'fresh-passed-tests.txt').read_text().splitlines())
assert set(expected)-passed==set((stage/'outstanding-tests.txt').read_text().splitlines())
assert set((root/'validation/stage412/fresh-passed-tests.txt').read_text().splitlines())<=passed
fixtures={p.removeprefix('validation/') for p in m['inputs'] if p.endswith('.initial')}
lines=(stage/'native-replay.log').read_text().splitlines();actual=[s[5:] for s in lines if s.startswith('PASS ')]
assert len(actual)==len(set(actual))==len(fixtures)==323 and set(actual)==fixtures
assert 'RETAINED_REPLAY_PASS 323/323' in lines and 'ALL_NATIVE_EXPORTS_PASS 238' in lines
assert any('NATIVE_ABI_SMOKE_PASS feature=178 abi=1' in s for s in lines)
for f in ('build.exit','regression-build.exit','final-test-build.exit','access.exit','contention.exit','thermal.exit','native-tests.exit','native-replay.exit'):assert (stage/f).read_text().strip()=='0',f
assert '14/14 synthetic audit cases passed.' in (stage/'platform-auditor-selftest.log').read_text()
script=(root/'Qualify-WindowsUnity.ps1').read_text();assert sha(stage/'freeze-manifest.json') in script and m['registry_sha256'] in script
assert g['linux_native_passed']==len(passed) and g['linux_native_not_run']==len(expected)-len(passed) and g['native_replay_passed']==len(actual)
print(f'FROZEN_INPUTS_PASS {len(paths)}; NATIVE_CTEST_PASS {len(passed)}/{len(expected)}; OUTSTANDING {len(expected)-len(passed)}; REPLAY_PASS {len(actual)}/{len(fixtures)}')
print('Records verified; Windows/Unity not executed in this increment.')
