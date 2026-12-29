"""Fail closed if a historical workflow is accidentally put back on push."""
from pathlib import Path
import re

root = Path(__file__).resolve().parents[2]
directory = root / ".github/workflows"
allow = {"development-gate.yml", "rbx001-gateway.yml", "one-time-branch-cleanup-20261211.yml"}
push = set()
manual = set()
scheduled = set()
for path in sorted(directory.glob("*.yml")):
    source = path.read_text(encoding="utf-8")
    match = re.search(r"(?ms)^on:\s*\n(.*?)(?=^\S|\Z)", source)
    if not match:
        raise SystemExit(f"Unrecognized workflow trigger syntax: {path.name}")
    trigger = match.group(1)
    if re.search(r"(?m)^  push:", trigger):
        push.add(path.name)
    if re.search(r"(?m)^  workflow_dispatch:", trigger):
        manual.add(path.name)
    if re.search(r"(?m)^  schedule:", trigger):
        scheduled.add(path.name)
    if path.name not in allow and path.name not in manual:
        raise SystemExit(f"Historical qualification not manually accessible: {path.name}")
    if path.name != "development-gate.yml" and re.search(r"(?m)^  pull_request(?:_target)?:", trigger):
        raise SystemExit(f"Unplanned PR gate: {path.name}")
assert push == allow, (push, allow)
assert scheduled == {"fe014-recovery.yml", "stage496-portability.yml"}, scheduled
rbx = (directory / "rbx001-gateway.yml").read_text()
assert "      - 'src/**'" not in rbx and "      - 'include/**'" not in rbx and "      - 'CMakeLists.txt'" not in rbx
print(f"CI_POLICY_PASS workflows={len(list(directory.glob('*.yml')))} push={len(push)} manual={len(manual)} scheduled={len(scheduled)} ordinary_engine_push=1")
