"""Pinned parent/candidate rollback traffic and checkpoint byte qualification.

Both executables use the current standalone harness, their respective
source AND headers, and the same compiler/options. The corpus is compared
as raw length-framed bytes, not solely by hash. Keep bulky corpora outside
the workflow evidence artifact, and retain logs/receipt instead.
"""
import hashlib
import io
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import zipfile

PARENT = "5677aef05582e3f7dc48e1b87c3de181ff62eebe"
PARENT_SOURCE = "c1b1cd8d8a099010134005992750f6da89b30622"
MODES = ("full_two_runs", "disabled", "ample", "deferred")
PHASES = ("other", "save_size", "save_buffer", "save", "load",
          "ordinary_tick", "due_rollback_prepare", "automatic_boundary",
          "audit", "replay_inclusive")


def require(ok, why):
    if not ok:
        raise RuntimeError(why)


def prepare(destination):
    if subprocess.run(["git", "cat-file", "-e", PARENT + "^{commit}"],
                      stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode:
        subprocess.run(["git", "fetch", "--depth=1", "origin", PARENT], check=True)
    source = subprocess.check_output(
        ["git", "rev-parse", PARENT + ":src/engine.cpp"], text=True).strip()
    require(source == PARENT_SOURCE, "unexpected parent engine blob")
    destination.mkdir(parents=True, exist_ok=False)
    archive = subprocess.check_output(
        ["git", "archive", "--format=zip", PARENT, "src", "include"])
    with zipfile.ZipFile(io.BytesIO(archive)) as z:
        z.extractall(destination)
    harness = Path("validation/stage582/native_allocation_probe.cpp")
    (destination / harness).parent.mkdir(parents=True)
    shutil.copyfile(harness, destination / harness)
    print(f"pinned parent={PARENT} source={source}")


def numbers(line):
    return {key: int(value) for key, value in re.findall(r"(\w+)=(\d+)", line)}


def profile(log):
    phases, summaries, history = {}, {}, {}
    scope = records = None
    contract = history_contract = 0
    for line in log.read_text(encoding="utf-8-sig").splitlines():
        if line.startswith("rollback history signature workload="):
            mode = re.search(r"workload=(\w+)", line)[1]
            require(mode not in history, "duplicate history receipt")
            history[mode] = numbers(line)
        elif line.startswith("PASS Stage582 due history rollback "):
            history_contract += 1
            require(numbers(line) == dict(real_append=1, near_full=1, full=1, indexed=1,
                                         noalloc_restore=1, retry=1, residual_bytes=0), "history rollback contract")
        elif line.startswith("phase workload="):
            mode, name = re.match(r"phase workload=(\w+) name=(\w+)", line).groups()
            require((mode, name) not in phases, "duplicate phase")
            phases[mode, name] = numbers(line)
        elif line.startswith("PASS Stage582 native allocation phase profile workload="):
            mode = re.search(r"workload=(\w+)", line)[1]
            require(mode not in summaries, "duplicate profile summary")
            summaries[mode] = numbers(line)
        elif line.startswith("PASS Stage582 native ordinary allocation scope "):
            require(scope is None, "duplicate scope")
            scope = numbers(line)
        elif line.startswith("PASS Stage582 save envelope corpus records="):
            require(records is None, "duplicate corpus receipt")
            records = numbers(line)["records"]
        elif line.startswith("PASS Stage582 save envelope contract "):
            contract += 1
            require(numbers(line) == dict(fixtures=26, sweeps=3, canaries=1,
                                         malformed=1, roundtrip=1), "contract receipt")
    require(contract == 1 and history_contract == 1 and set(history) == set(MODES) and scope is not None and records == 745, "missing scope/contract/corpus")
    require(set(summaries) == set(MODES) and set(phases) == {
        (mode, p) for mode in MODES for p in PHASES}, "incomplete profile")
    require(scope["residual_bytes"] == 0 and scope["allocations"] == scope["frees"],
            "full allocation scope")
    for mode in MODES:
        summary = summaries[mode]
        if mode == "full_two_runs":
            summary["peak_increment_bytes"] = scope["peak_increment_bytes"]
            require(summary["requested_bytes"] == scope["total_requested_bytes"]
                    and summary["allocations"] == scope["allocations"], "full totals")
        require(summary["residual_bytes"] == 0 and
                summary["peak_increment_bytes"] <= 64 * 1024 * 1024, "live allocation bound")
        require(sum(phases[mode, p]["requested_bytes"] for p in PHASES)
                == summary["requested_bytes"], "phase byte reconciliation")
        require(sum(phases[mode, p]["allocations"] for p in PHASES)
                == summary["allocations"], "phase call reconciliation")
    return phases, summaries, records, history


def compare_corpus(parent, candidate, expected):
    digest = hashlib.sha256()
    count = total = 0
    with parent.open("rb") as a, candidate.open("rb") as b:
        while True:
            h, k = a.read(4), b.read(4)
            require(h == k, f"checkpoint length differs at record {count}")
            if not h:
                break
            require(len(h) == 4, "truncated checkpoint frame")
            n, = struct.unpack("<I", h)
            require(0 < n <= 4 * 1024 * 1024, "invalid record size")
            x, y = a.read(n), b.read(n)
            require(len(x) == n and x == y, f"checkpoint differs at record {count}")
            digest.update(h)
            digest.update(x)
            count += 1
            total += n
    require(count == expected, "record count mismatch")
    print(f"exact raw checkpoint corpus records={count} payload_bytes={total} "
          f"framed_sha256={digest.hexdigest()}")


def compare(parent_log, candidate_log, parent_corpus, candidate_corpus):
    original, old_summaries, records, old_history = profile(parent_log)
    revised, new_summaries, new_records, new_history = profile(candidate_log)
    require(records == new_records, "different corpus size")
    compare_corpus(parent_corpus, candidate_corpus, records)
    for mode in MODES:
        old = original[mode, "due_rollback_prepare"]["requested_bytes"]
        new = revised[mode, "due_rollback_prepare"]["requested_bytes"]
        before, after = old_summaries[mode], new_summaries[mode]
        h, k = old_history[mode], new_history[mode]
        require(h["expected_reserve_bytes"] == k["expected_reserve_bytes"] and
                h["record_copy_bytes"] == k["record_copy_bytes"], f"{mode}: history trajectory")
        due = before["due_backups"]
        require(h["matching_allocations"] == due and h["matching_bytes"] == h["expected_reserve_bytes"]
                and k["matching_allocations"] == k["matching_bytes"] == 0, f"{mode}: reserve signature")
        if due:
            require(old > 0 and 100 * new <= 20 * old, f"{mode}: rollback reduction below 80%")
            require(after["requested_bytes"] < before["requested_bytes"], f"{mode}: total traffic")
            require(old-new == h["matching_bytes"], f"{mode}: unexplained rollback traffic change")
        else:
            require(old == new == 0 and after["requested_bytes"] == before["requested_bytes"],
                    f"{mode}: disabled workload changed")
        for phase in PHASES:
            if phase not in ("due_rollback_prepare", "replay_inclusive"):
                require(revised[mode, phase] == original[mode, phase], f"{mode}: unrelated phase changed: {phase}")
        require(after["peak_increment_bytes"] <= before["peak_increment_bytes"], f"{mode}: peak increased")
        require(all(after[k] == before[k] for k in
                    ("due_backups", "automatic_boundaries", "deferred")), f"{mode}: scheduler receipt")
        print(f"rollback comparison mode={mode} parent_bytes={old} candidate_bytes={new} "
              f"reduction_percent={(1-new/old)*100 if old else 0:.3f} "
              f"removed_history_reserve_bytes={h['matching_bytes']} "
              f"parent_peak={before['peak_increment_bytes']} candidate_peak={after['peak_increment_bytes']}")
    print("PASS Stage582 due rollback optimization modes=4 byte_identical=745 "
          "min_due_reduction_percent=80 history_reserve_removed=1 peak_nonincrease=1")


def maximum_receipt(log):
    lines = [line for line in log.read_text(encoding="utf-8-sig").splitlines()
             if line.startswith("PASS Stage582 maximum save workspace ")]
    require(len(lines) == 1, "missing or duplicate maximum workspace receipt")
    result = numbers(lines[0])
    for key, expected in dict(cells=4194304, population=4, runs=2, residual_bytes=0,
                              short_buffer=1, canaries=1, repeat_exact=1,
                              cold_roundtrip=1, limit_bytes=1024**3).items():
        require(result[key] == expected, f"maximum receipt: {key}")
    require(100*1024**2 < result["save_bytes"] < 256*1024**2, "maximum save size")
    require(0 < result["peak_increment_bytes"] <= result["limit_bytes"] and
            result["allocations"] == result["frees"] > 0, "maximum allocation bound")
    return result


def compare_maximum(parent_log, candidate_log, parent_image, candidate_image):
    before, after = maximum_receipt(parent_log), maximum_receipt(candidate_log)
    size = before["save_bytes"]
    require(size == after["save_bytes"] == parent_image.stat().st_size ==
            candidate_image.stat().st_size, "maximum raw save length")
    digest = hashlib.sha256()
    compared = 0
    with parent_image.open("rb") as a, candidate_image.open("rb") as b:
        while True:
            x, y = a.read(1024**2), b.read(1024**2)
            require(x == y, f"maximum save bytes differ at chunk offset {compared}")
            if not x:
                break
            digest.update(x)
            compared += len(x)
    require(compared == size, "maximum raw save incomplete")
    old, new = before["requested_bytes"], after["requested_bytes"]
    require(old > 0 and new <= old, "maximum save traffic increased")
    require(after["peak_increment_bytes"] <= before["peak_increment_bytes"], "maximum peak increased")
    print(f"maximum exact raw checkpoint bytes={size} sha256={digest.hexdigest()} "
          f"parent_requested_bytes={old} candidate_requested_bytes={new} "
          f"reduction_percent={(1-new/old)*100:.3f} "
          f"parent_peak={before['peak_increment_bytes']} candidate_peak={after['peak_increment_bytes']}")
    print("PASS Stage582 maximum save workspace comparison byte_identical=1 "
          "save_traffic_nonincrease=1 peak_nonincrease=1")


if __name__ == "__main__":
    if len(sys.argv) == 3 and sys.argv[1] == "prepare":
        prepare(Path(sys.argv[2]))
    elif len(sys.argv) == 6 and sys.argv[1] == "compare":
        compare(*map(Path, sys.argv[2:]))
    elif len(sys.argv) == 6 and sys.argv[1] == "compare-maximum":
        compare_maximum(*map(Path, sys.argv[2:]))
    else:
        raise SystemExit("prepare DEST | compare PARENT_LOG CANDIDATE_LOG PARENT_CORPUS CANDIDATE_CORPUS | compare-maximum PARENT_LOG CANDIDATE_LOG PARENT_IMAGE CANDIDATE_IMAGE")
