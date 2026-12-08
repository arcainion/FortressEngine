#!/usr/bin/env python3
"""Bounded native qualification: each case has its own output and clean exit receipt.

Input: CTest --show-only=json-v1 from the actual build directory, list of exact
registered case names, evidence directory. Never infer PASS from a log marker.
Existing receipts are not reused; choose a fresh evidence directory for retries.
"""
import argparse, concurrent.futures, hashlib, json, subprocess, time
from pathlib import Path


def sha(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('inventory', type=Path)
    p.add_argument('names', type=Path)
    p.add_argument('build', type=Path)
    p.add_argument('evidence', type=Path)
    p.add_argument('--timeout', type=float, default=30)
    p.add_argument('--jobs', type=int, default=2)
    a = p.parse_args()
    if a.jobs < 1 or a.timeout <= 0:
        p.error('positive jobs and timeout required')
    requested = a.names.read_text().splitlines()
    cases = {t['name']: t for t in json.loads(a.inventory.read_text())['tests']}
    if not requested or len(requested) != len(set(requested)) or any(n not in cases for n in requested):
        p.error('case list must be nonempty, unique, and registered')
    a.evidence.mkdir(parents=True, exist_ok=False)
    build = a.build.resolve()
    library = build / 'libFortressEngine.so'
    libhash = sha(library) if library.is_file() else None
    metadata = {'inventory_sha256': sha(a.inventory), 'shared_library_sha256': libhash,
                'timeout_seconds': a.timeout, 'jobs': a.jobs, 'requested': requested}
    (a.evidence / 'run.json').write_text(json.dumps(metadata, indent=2) + '\n')

    def run(name):
        t = cases[name]
        cmd = t.get('command', [])
        if not cmd or not Path(cmd[0]).is_file():
            return {'name': name, 'status': 'NOT_BUILT', 'returncode': None}
        exe = Path(cmd[0]).resolve()
        if not exe.is_relative_to(build):
            return {'name': name, 'status': 'INVALID_EXECUTABLE', 'returncode': None}
        cwd = build
        for prop in t.get('properties', []):
            if prop['name'] == 'WORKING_DIRECTORY':
                cwd = Path(prop['value'])
            elif prop['name'] in {'ENVIRONMENT', 'ENVIRONMENT_MODIFICATION', 'WILL_FAIL', 'SKIP_RETURN_CODE', 'PASS_REGULAR_EXPRESSION', 'FAIL_REGULAR_EXPRESSION', 'SKIP_REGULAR_EXPRESSION', 'DISABLED', 'FIXTURES_REQUIRED', 'FIXTURES_SETUP', 'FIXTURES_CLEANUP'}:
                # Do not replace CTest's special outcome or fixture semantics.
                return {'name': name, 'status': 'REQUIRES_CTEST', 'returncode': None, 'property': prop['name']}
        if Path(name).name != name:
            return {'name': name, 'status': 'INVALID_NAME', 'returncode': None}
        start = time.monotonic()
        h = sha(exe)
        with (a.evidence / (name + '.log')).open('wb') as out:
            try:
                r = subprocess.run(cmd, cwd=cwd, stdout=out, stderr=subprocess.STDOUT, timeout=a.timeout)
                rc, status = r.returncode, 'PASS' if r.returncode == 0 else 'FAIL'
            except subprocess.TimeoutExpired:
                rc, status = None, 'TIMEOUT'
            except OSError as e:
                rc, status = None, 'EXECUTION_ERROR'
                out.write(str(e).encode())
        if sha(exe) != h or (libhash is not None and sha(library) != libhash):
            status = 'BINARY_CHANGED'
        return {'name': name, 'status': status, 'returncode': rc, 'executable_sha256': h,
                'command': cmd, 'seconds': round(time.monotonic()-start, 6)}

    completed = []
    with (a.evidence / 'results.jsonl').open('w') as out, concurrent.futures.ThreadPoolExecutor(max_workers=a.jobs) as pool:
        for future in concurrent.futures.as_completed([pool.submit(run, n) for n in requested]):
            result = future.result()
            completed.append(result)
            line = json.dumps(result)
            out.write(line + '\n')
            out.flush()
            print(line, flush=True)
    return 0 if all(r['status'] == 'PASS' for r in completed) else 1

if __name__ == '__main__':
    raise SystemExit(main())
