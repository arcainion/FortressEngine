import json, pathlib, sys
group, inventory, evidence = sys.argv[1:]
root = pathlib.Path(__file__).resolve().parent
groups = json.loads((root/'native-groups.json').read_text())
expected = set(groups[group]['names'])
actual = {t['name'] for t in json.loads(pathlib.Path(inventory).read_text())['tests']}
assert expected and actual == expected, (expected-actual,actual-expected)
assert expected <= set((root/'baseline-outstanding-tests.txt').read_text().splitlines())
pathlib.Path(evidence).write_text('\n'.join(sorted(expected))+'\n')
