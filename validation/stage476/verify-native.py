import json,pathlib,sys
root=pathlib.Path(__file__).resolve().parent
groups=json.loads((root/'linux-groups.json').read_text())
group=groups[int(sys.argv[1])]
expected=set(group['names'])
flat=[n for g in groups for n in g['names']]
rows=json.loads(pathlib.Path(sys.argv[2]).read_text())['tests']
actual={t['name']:t for t in rows}
assert len(rows)==len(actual), 'duplicate actual registrations'
assert len(flat)==len(set(flat)), 'duplicate manifest names'
assert set(flat)==set(actual), f'registration mismatch: missing={sorted(set(flat)-set(actual))}, extra={sorted(set(actual)-set(flat))}'
assert {pathlib.Path(actual[n]['command'][0]).stem for n in expected}==set(group['targets']), 'target mismatch'
print('|'.join(sorted(expected)))
