# Verify coverage union from committed stage-specific receipts; not a test rerun.
import json
from pathlib import Path
v=Path(__file__).resolve().parents[1]
def lines(p):return (v/p).read_text().splitlines()
def obj(p):return json.loads((v/p).read_text())
registry=[n for names in obj('stage471/registry.json').values() for n in names]
batches=[lines('stage471/fresh-passed-tests.txt'),next(j['native_passed_names'] for j in obj('stage472/ci-receipts.json')['jobs'] if j.get('verified_native_pass')),obj('stage473/ci-receipts.json')['new_registered_linux_passes'],lines('stage474/new-qualified-native-tests.txt'),lines('stage475/new-qualified-native-tests.txt'),obj('stage476/prior-closure-receipts.json')['linux_final_15']]
flat=[n for batch in batches for n in batch]
assert len(registry)==len(set(registry))==589
assert len(flat)==len(set(flat))==589 and set(flat)==set(registry)
print(json.dumps({'batch_counts':[len(b) for b in batches],'total':len(flat),'unique':len(set(flat)),'missing':[],'extra':[]}))
