import json,pathlib,sys
root=pathlib.Path(__file__).resolve().parent
groups=json.loads((root/'linux-groups.json').read_text())
group=groups[int(sys.argv[1])]
expected=set(group['names'])
flat=[n for g in groups for n in g['names']]
actual={t['name']:t for t in json.loads(pathlib.Path(sys.argv[2]).read_text())['tests']}
assert len(flat)==len(set(flat))==589 and set(flat)==set(actual), 'registration mismatch'
assert {pathlib.Path(actual[n]['command'][0]).stem for n in expected}==set(group['targets']), 'target mismatch'
print('|'.join(sorted(expected)))
