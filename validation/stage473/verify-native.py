#!/usr/bin/env python3
import json, pathlib, sys
group, inventory, evidence = sys.argv[1:]
root = pathlib.Path(__file__).resolve().parents[2]
groups = json.loads((root/'validation/stage473/native-groups.json').read_text())
expected = set(groups[group]['names'])
outstanding = set((root/'validation/stage473/baseline-outstanding-tests.txt').read_text().splitlines())
actual = {t['name'] for t in json.loads(pathlib.Path(inventory).read_text())['tests']}
if not expected or actual != expected or not expected <= outstanding:
    raise SystemExit(f'Unexpected registration: missing {expected-actual}, extra {actual-expected}')
pathlib.Path(evidence).write_text('\n'.join(sorted(expected))+'\n')
