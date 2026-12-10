"""Independent public source digest inventory; no host evidence is uploaded."""
import sys,json,hashlib
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"stage507"))
import verify_platform as p
REF="d78c51a892b566b74f32d34865c95eccb3ee6ba3"
e=Path("evidence")
expected,tests,hashes=p.load_contract({p.STATUS:json.dumps({"checkoutCommit":REF}).encode()})
assert p.tree(REF)==p.tree("HEAD") and len(hashes)==1557 and len(tests)==589
assert len([n for n in hashes if n.endswith((".initial",".journal",".expected"))])==1299
(e/"frozen-reference.json").write_text(json.dumps({"checkout":REF,"source_tree":p.tree(REF),"expected":expected,"tests":sorted(tests),"hashes":{n:sorted(v) for n,v in hashes.items()}},sort_keys=True,indent=2)+"\n")
# Include the exact established verifier and release gate for offline review.
for n in ("validation/stage507/verify_platform.py","validation/stage508/release_gate.py","validation/stage505/closure.json"):
    (e/Path(n).name).write_bytes(p.git("show",REF+":"+n))
print("PASS independent source digest reference",len(hashes),"inputs",len(tests),"tests")
