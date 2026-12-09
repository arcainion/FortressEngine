#!/usr/bin/env bash
# Reproducible single-runner or local WSL recovery gate. Never mark a
# missing executable, failed command, or partial receipt as qualified.
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "$root"
mode="${1:-all}"
case "$mode" in all|targeted|profile) ;; *) echo "usage: $0 [all|targeted|profile] [evidence-dir]" >&2; exit 2;; esac
e="${2:-$(mktemp -d /tmp/fortress-stage495.XXXXXX)}"
mkdir -p "$e"
e="$(cd "$e" && pwd)"
if [[ -e "$e/status.txt" ]]; then echo "use a fresh evidence directory" >&2; exit 2; fi
printf 'INCOMPLETE\n' > "$e/status.txt"
trap 'rc=$?; if ((rc)); then printf "FAILED_OR_BLOCKED exit=%s\n" "$rc" > "$e/status.txt"; fi' EXIT
command -v git clang++ python3 sha256sum >/dev/null
git rev-parse HEAD > "$e/commit.txt"
git diff --quiet HEAD -- src include tests validation/stage494 validation/stage495 || { echo "tracked input modifications detected"; exit 2; }
clang++ --version > "$e/compiler.txt"
uname -a > "$e/platform.txt"
sha256sum src/engine.cpp include/*.h validation/stage494/*.cpp tests/large_world_terrain_commit_profile.cpp validation/stage495/run.sh > "$e/inputs.sha256"
flags=(-std=c++17 -DDF_BUILD -Iinclude -O1 -DNDEBUG -w -fno-inline-functions -fno-vectorize -fno-slp-vectorize)
build(){
  local probe="$1"
  clang++ "${flags[@]}" "validation/stage494/$probe.cpp" -o "$e/$probe" 2>&1 | tee "$e/$probe-build.log"
  sha256sum "$e/$probe" >> "$e/executables.sha256"
}
execute(){
  local probe="$1" label="$2"; shift 2
  if [[ -x /usr/bin/time ]]; then /usr/bin/time -v "$e/$probe" "$@" 2>&1 | tee "$e/$label.log"
  else "$e/$probe" "$@" 2>&1 | tee "$e/$label.log"; fi
}
if [[ "$mode" != profile ]]; then
  for probe in mark-phases active-frontier remote-foundation multi-column; do
    build "$probe"
    execute "$probe" "$probe" 19
  done
  grep -Fx 'PASS all five structural scheduler phases' "$e/mark-phases.log"
  for phase in 0 1 2 3 4; do grep -E "^PASS structural mark phase=$phase sites=[1-9][0-9]* " "$e/mark-phases.log"; done
  grep -E '^PASS active structural frontier rollback .*sites=[1-9][0-9]*' "$e/active-frontier.log"
  grep -Fx 'PASS read-only certificate selector affected/disjoint/cold fallback' "$e/remote-foundation.log"
  for cold in 0 1; do grep -E "^PASS remote ordinary foundation three-surface cascade cold=$cold sites=[1-9][0-9]* " "$e/remote-foundation.log"; done
  grep -E '^PASS simultaneous two-column cross-chunk cascade sites=[1-9][0-9]* ' "$e/multi-column.log"
fi
if [[ "$mode" != targeted ]]; then
  build profile
  for side in 128 256; do
    execute profile "profile-$side" "$side"
    grep -F "PASS populated structural transaction profile side=$side workers=" "$e/profile-$side.log"
  done
  python3 - "$e" <<'PY'
import pathlib, re, statistics, sys, json
e=pathlib.Path(sys.argv[1])
out={}
# Stage493 measured peak minus the exact dense mark allocation, plus 64 KiB
# tolerance for ordinary allocator-request variation; no wall-clock threshold.
for side, workers, previous in ((128,100,762072),(256,1000,5076464)):
    log=(e/f"profile-{side}.log").read_text()
    rows=[dict(re.findall(r"(\w+)=([^ ]+)",line)) for line in log.splitlines() if line.startswith("PROFILE ")]
    assert len(rows)==5 and {int(r["trial"]) for r in rows}==set(range(5)), (side,"trial inventory")
    assert all(int(r["side"])==side and int(r["workers"])==workers for r in rows)
    positions=re.findall(rf"^PASS populated structural rollback sample side={side} position=(\d+)$",log,re.M)
    assert len(positions)==3 and len(set(positions))==3,(side,"fault inventory")
    med={k:statistics.median(float(r[k]) for r in rows) for k in ("ms","calls","peak","requested","selector_ns")}
    limit=previous-side*side*(side//4)+65536
    assert max(int(r["peak"]) for r in rows)<=limit,(side,"requested memory gate",limit,med)
    out[str(side)]={"workers":workers,"median":med,"peak_limit_bytes":limit,"fault_positions":positions}
(e/"profile-summary.json").write_text(json.dumps(out,indent=2)+"\n")
print(json.dumps(out,indent=2))
PY
fi
sha256sum -c "$e/inputs.sha256" > "$e/input-verification.log"
sha256sum -c "$e/executables.sha256" > "$e/executable-verification.log"
printf 'PASS_%s\n' "$mode" > "$e/status.txt"
echo "PASS Stage495 $mode evidence=$e"
