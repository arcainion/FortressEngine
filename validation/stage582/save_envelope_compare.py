"""Pinned baseline rollback/tick traffic and checkpoint byte qualification.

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
from tick_phase_instrument import instrument

PARENT = "27997752752890d04e1a23e2bb823946ca410bad"
PARENT_SOURCE = "fef603e5e42ef52ce080057b6621f8a7fba943c1"
ROLLBACK_PARENT = "5677aef05582e3f7dc48e1b87c3de181ff62eebe"
ROLLBACK_SOURCE = "c1b1cd8d8a099010134005992750f6da89b30622"
SUBPHASES = ("outside_tick", "setup", "structural", "rescue", "fluid", "thermal",
             "growth_planning", "worker_preparation", "worker_update", "final_reconciliation")
MODES = ("full_two_runs", "disabled", "ample", "deferred")
PHASES = ("other", "save_size", "save_buffer", "save", "load",
          "ordinary_tick", "due_rollback_prepare", "automatic_boundary",
          "audit", "replay_inclusive")


def require(ok, why):
    if not ok:
        raise RuntimeError(why)


def prepare(destination, ref=PARENT, expected_source=PARENT_SOURCE):
    if subprocess.run(["git", "cat-file", "-e", ref + "^{commit}"],
                      stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode:
        subprocess.run(["git", "fetch", "--depth=1", "origin", ref], check=True)
    source = subprocess.check_output(
        ["git", "rev-parse", ref + ":src/engine.cpp"], text=True).strip()
    require(source == expected_source, "unexpected parent engine blob")
    destination.mkdir(parents=True, exist_ok=False)
    archive = subprocess.check_output(
        ["git", "archive", "--format=zip", ref, "src", "include"])
    with zipfile.ZipFile(io.BytesIO(archive)) as z:
        z.extractall(destination)
    engine = destination / "src/engine.cpp"
    require(subprocess.check_output(["git", "hash-object", str(engine)], text=True).strip()
            == expected_source, "archived engine bytes differ")
    # Only insert the same optional diagnostic boundaries; the baseline
    # production logic stays pinned to its verified blob.
    engine.write_text(instrument(engine.read_text()))
    print("instrumented baseline with exact tick phase anchors")
    harness = Path("validation/stage582/native_allocation_probe.cpp")
    (destination / harness).parent.mkdir(parents=True)
    shutil.copyfile(harness, destination / harness)
    print(f"pinned parent={ref} source={source}")


def numbers(line):
    return {key: int(value) for key, value in re.findall(r"(\w+)=(\d+)", line)}


def profile(log):
    phases, summaries, history, subphases, chunks = {}, {}, {}, {}, {}
    scope = records = calibration = None
    contract = history_contract = 0
    for line in log.read_text(encoding="utf-8-sig").splitlines():
        if line.startswith("history allocation calibration "):
            require(calibration is None, "duplicate history allocation calibration")
            calibration = numbers(line)
            require(calibration["payload_bytes"] == 65536 * 28 and calibration["allocations"] == 1 and
                    calibration["requested_bytes"] == calibration["payload_bytes"] + calibration["overhead_bytes"] and
                    0 <= calibration["overhead_bytes"] <= 128, "invalid history allocator calibration")
        elif line.startswith("tick chunk receipt workload="):
            mode = re.search(r"workload=(\w+)", line)[1]
            require(mode not in chunks, "duplicate chunk receipt")
            chunks[mode] = numbers(line)
        elif line.startswith("tick subphase workload="):
            mode, scope_name, name = re.match(r"tick subphase workload=(\w+) scope=(\w+) name=(\w+)", line).groups()
            key = (mode, scope_name, name)
            require(key not in subphases, "duplicate tick subphase")
            subphases[key] = numbers(line)
        elif line.startswith("rollback history signature workload="):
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
    require(set(chunks) == set(MODES) and calibration is not None and contract == 1 and history_contract == 1 and set(history) == set(MODES) and scope is not None and records == 745, "missing scope/contract/corpus")
    require(set(summaries) == set(MODES) and set(phases) == {
        (mode, p) for mode in MODES for p in PHASES}, "incomplete profile")
    require(scope["residual_bytes"] == 0 and scope["allocations"] == scope["frees"],
            "full allocation scope")
    for mode in MODES:
        summary = summaries[mode]
        require(history[mode]["expected_reserve_bytes"] == calibration["requested_bytes"] * summary["due_backups"],
                f"{mode}: history calibration mismatch")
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
        require(set(subphases) == {(m, scope_name, name) for m in MODES
                                    for scope_name in ("ordinary", "replay") for name in SUBPHASES},
                "incomplete tick subphase receipt")
        for scope_name, phase in (("ordinary", "ordinary_tick"), ("replay", "replay_inclusive")):
            for k in ("requested_bytes", "allocations"):
                require(sum(subphases[mode, scope_name, n][k] for n in SUBPHASES)
                        == phases[mode, phase][k], f"{mode}: {scope_name} subphase reconciliation")
    return phases, summaries, records, history, subphases, chunks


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


def compare_rollback(parent_log, candidate_log, parent_corpus, candidate_corpus):
    original, old_summaries, records, old_history, old_sub, old_chunks = profile(parent_log)
    revised, new_summaries, new_records, new_history, new_sub, new_chunks = profile(candidate_log)
    require(records == new_records, "different corpus size")
    compare_corpus(parent_corpus, candidate_corpus, records)
    require(old_chunks == new_chunks, "rollback comparison changed tick chunk trajectory")
    for mode in MODES:
        old = original[mode, "due_rollback_prepare"]["requested_bytes"]
        new = revised[mode, "due_rollback_prepare"]["requested_bytes"]
        before, after = old_summaries[mode], new_summaries[mode]
        h, k = old_history[mode], new_history[mode]
        require(h["expected_reserve_bytes"] == k["expected_reserve_bytes"] and
                h["record_copy_bytes"] == k["record_copy_bytes"], f"{mode}: history trajectory")
        due = before["due_backups"]
        # The independently calibrated allocator request includes STL
        # large-block alignment padding (observed +39 on MSVC).
        require(h["matching_allocations"] == due and h["matching_bytes"] == h["expected_reserve_bytes"]
                and k["matching_allocations"] == k["matching_bytes"] == 0, f"{mode}: reserve signature")
        if due:
            require(old > 0 and 100 * new <= 20 * old, f"{mode}: rollback reduction below 80%")
            require(after["requested_bytes"] < before["requested_bytes"], f"{mode}: total traffic")
            require(old-new == h["expected_reserve_bytes"], f"{mode}: unexplained rollback traffic change")
            require(original[mode, "due_rollback_prepare"]["allocations"] -
                    revised[mode, "due_rollback_prepare"]["allocations"] == due,
                    f"{mode}: unexplained rollback allocation-count change")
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
              f"removed_history_reserve_bytes={h['expected_reserve_bytes']} "
              f"size_signature_matches={h['matching_allocations']} "
              f"parent_peak={before['peak_increment_bytes']} candidate_peak={after['peak_increment_bytes']}")
    print("PASS Stage582 due rollback optimization modes=4 byte_identical=745 "
          "min_due_reduction_percent=80 history_reserve_removed=1 peak_nonincrease=1")


def compare(parent_log, candidate_log, parent_corpus, candidate_corpus):
    original, old_summaries, records, old_history, old_sub, old_chunks = profile(parent_log)
    revised, new_summaries, new_records, new_history, new_sub, new_chunks = profile(candidate_log)
    require(records == new_records, "different corpus size")
    compare_corpus(parent_corpus, candidate_corpus, records)
    require(old_history == new_history, "history reserve trajectory changed")
    for mode in MODES:
        before, after = old_summaries[mode], new_summaries[mode]
        old = original[mode, "ordinary_tick"]["requested_bytes"]
        new = revised[mode, "ordinary_tick"]["requested_bytes"]
        h, k = old_chunks[mode], new_chunks[mode]
        require(k["changed_detaches"] == h["changed_detaches"], f"{mode}: actual terrain mutations")
        if before["due_backups"]:
            require(k["unchanged_detaches"] < h["unchanged_detaches"], f"{mode}: unnecessary chunk copies remain")
            require(new < old, f"{mode}: tick traffic did not improve")
            require(after["requested_bytes"] < before["requested_bytes"], f"{mode}: total traffic")
        else:
            require(k == h and k["unchanged_detaches"] == k["changed_detaches"] == 0,
                    f"{mode}: disabled chunk receipt")
            require(new <= old, f"{mode}: disabled tick traffic")
        if mode == "full_two_runs":
            require(100*new <= 70*old, "full ordinary tick reduction below 30%")
        require(after["requested_bytes"] <= before["requested_bytes"] and
                after["peak_increment_bytes"] <= before["peak_increment_bytes"], f"{mode}: total or peak increased")
        require(all(after[n] == before[n] for n in ("due_backups", "automatic_boundaries", "deferred")),
                f"{mode}: scheduler receipt")
        for phase in PHASES:
            if phase not in ("ordinary_tick", "replay_inclusive"):
                require(revised[mode, phase]["requested_bytes"] <= original[mode, phase]["requested_bytes"],
                        f"{mode}: unrelated phase increased: {phase}")
        for scope_name in ("ordinary", "replay"):
            for name in SUBPHASES:
                a, b = old_sub[mode, scope_name, name], new_sub[mode, scope_name, name]
                print(f"tick comparison mode={mode} scope={scope_name} name={name} "
                      f"parent_bytes={a['requested_bytes']} candidate_bytes={b['requested_bytes']} "
                      f"parent_calls={a['allocations']} candidate_calls={b['allocations']}")
        print(f"tick comparison mode={mode} parent_bytes={old} candidate_bytes={new} "
              f"reduction_percent={(1-new/old)*100 if old else 0:.3f} "
              f"parent_unchanged_detaches={h['unchanged_detaches']} candidate_unchanged_detaches={k['unchanged_detaches']} "
              f"changed_detaches={k['changed_detaches']}")
    print("PASS Stage582 ordinary tick optimization modes=4 byte_identical=745 "
          "min_full_tick_reduction_percent=30 chunk_nonmutating_reduction=1 peak_nonincrease=1")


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
    elif len(sys.argv) == 3 and sys.argv[1] == "prepare-rollback":
        prepare(Path(sys.argv[2]), ROLLBACK_PARENT, ROLLBACK_SOURCE)
    elif len(sys.argv) == 6 and sys.argv[1] == "compare-rollback":
        compare_rollback(*map(Path, sys.argv[2:]))
    elif len(sys.argv) == 6 and sys.argv[1] == "compare":
        compare(*map(Path, sys.argv[2:]))
    elif len(sys.argv) == 6 and sys.argv[1] == "compare-maximum":
        compare_maximum(*map(Path, sys.argv[2:]))
    else:
        raise SystemExit("prepare DEST | prepare-rollback DEST | compare-rollback PARENT_LOG CANDIDATE_LOG PARENT_CORPUS CANDIDATE_CORPUS | compare PARENT_LOG CANDIDATE_LOG PARENT_CORPUS CANDIDATE_CORPUS | compare-maximum PARENT_LOG CANDIDATE_LOG PARENT_IMAGE CANDIDATE_IMAGE")
