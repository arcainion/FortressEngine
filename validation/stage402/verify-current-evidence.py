#!/usr/bin/env python3
"""Combine only current frozen v3d.101 production evidence; v3d.102 is evidence-only."""
import hashlib,json,pathlib,re,subprocess,sys,xml.etree.ElementTree as ET
H=pathlib.Path(__file__).resolve().parent; R=H.parents[1]; B=H.parent/'stage401'
def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest()
def require(ok,msg):
    if not ok: raise RuntimeError(msg)
def read(p): return json.loads(p.read_text())
def verify():
    baseline=json.loads(subprocess.check_output([sys.executable,str(B/'verify-frozen-evidence.py')],cwd=R,text=True))
    manifest=read(B/'freeze-manifest.json'); registry=read(B/'registry.json'); names={n for v in registry.values() for n in v}
    record=read(H/'evidence-register.json');require(record['manifest_sha256']==sha(B/'freeze-manifest.json'),'manifest mismatch');require(record['registry_sha256']==sha(B/'registry.json'),'registry mismatch')
    require(record['source_sha256']==manifest['inputs']['src/engine.cpp'],'source mismatch')
    require(record['linux_library_sha256']==read(B/'release-gates.json')['linux_library_sha256'],'library mismatch')
    for name,digest in record['files'].items(): require(sha(H/name)==digest,'evidence hash mismatch: '+name)
    old=set((B/'fresh-passed-tests.txt').read_text().splitlines()); require(len(old)==baseline['fresh_passed'] and old<=names,'baseline tests mismatch')
    fresh=set(); failed=set()
    for report in record['reports']:
        require(report['xml'] in record['files'] and report['exit'] in record['files'],'unbound report evidence'); p=H/report['xml']; cases=ET.parse(p).findall('.//testcase'); actual=[c.get('name') for c in cases]
        require(len(actual)==len(set(actual)) and set(actual)==set(report['expected']) and set(actual)<=names,'CTest inventory mismatch: '+p.name)
        passed={c.get('name') for c in cases if c.get('status')=='run' and all(c.find(k) is None for k in ('failure','error','skipped'))}
        failed.update(set(actual)-passed); fresh.update(passed)
        require((H/report['exit']).read_text().strip()==('0' if passed==set(actual) else '8'),'CTest exit inconsistent: '+p.name)
    combined=(old|fresh)-failed
    replay=False
    if 'native-replay.exit' in record['files'] and (H/'native-replay.exit').read_text().strip()=='0':
        text=(H/'native-replay.log').read_text(); paths=re.findall(r'^PASS (.+\.initial)\s*$',text,re.M); expected={p.removeprefix('validation/') for p in manifest['inputs'] if p.endswith('.initial')}
        replay=len(paths)==len(set(paths))==296 and set(paths)==expected and all(m in text for m in ('ALL_NATIVE_EXPORTS_PASS 231','NATIVE_ABI_SMOKE_PASS','CONTINUOUS_SIMULATION_PASS 10000 ticks','RETAINED_REPLAY_PASS 296/296'))
        require(replay,'replay evidence incomplete')
    memory=False
    if 'memory-profile.exit' in record['files'] and (H/'memory-profile.exit').read_text().strip()=='0':
        text=(H/'memory-profile.log').read_text(); m=re.search(r'max_rss_growth_kib=(\d+) max_wrapped_heap_peak_net_usable_bytes=(\d+) max_wrapped_heap_usable_traffic_bytes=(\d+) trials=1 checkpoint_comparison_restoration=PASS',text)
        require(m and int(m[1])<=256*1024 and int(m[2])<=256*1024**2 and int(m[3])>0,'memory evidence incomplete or exceeds scoped budget'); memory=True
    platform=json.loads(subprocess.check_output([sys.executable,str(B/'audit-platform-evidence.py'),str(H/'platform-evidence.zip')],cwd=R,text=True));require(platform['windows_native']=='PASS_RECORDED' and platform['unity']=='PASS_RECORDED','platform gates incomplete')
    return {'registered':len(names),'fresh_executed_passes':len(fresh-failed),'retained_current_candidate_passes':len(old-fresh-failed),'combined_passed':len(combined),'failed':sorted(failed),'outstanding':sorted(names-combined-failed),'linux_replay_pass':replay,'scoped_memory_pass':memory,'windows_unity':'PASS_RECORDED','complete_native_gate':len(combined)==390 and not failed,'series_closed':False,'note':'Platform evidence is audited records, not independently executed. Formal release owner disposition remains separate.'}
if __name__=='__main__':
    try: print(json.dumps(verify(),indent=2))
    except (RuntimeError,OSError,ValueError,KeyError,ET.ParseError,subprocess.CalledProcessError) as e: print(e,file=sys.stderr);sys.exit(1)
