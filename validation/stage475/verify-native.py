#!/usr/bin/env python3
"""Select exact registered CTest cases and verify executable mapping before build."""
import json, pathlib, sys
root=pathlib.Path(__file__).resolve().parent
groups=json.loads((root/'native-groups.json').read_text())
group=groups[int(sys.argv[1])]
inventory=json.loads(pathlib.Path(sys.argv[2]).read_text())['tests']
byname={t['name']:t for t in inventory}
expected=set(group['names'])
assert len(byname)==589 and len(expected)==len(group['names'])
assert expected<=set(byname)
actual_targets={pathlib.Path(byname[n]['command'][0]).stem for n in expected}
assert actual_targets==set(group['targets']), (actual_targets,set(group['targets']))
print('|'.join(sorted(expected)))
