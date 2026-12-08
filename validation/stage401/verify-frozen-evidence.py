#!/usr/bin/env python3
"""Verify current candidate input and targeted execution evidence; never credit historical tests."""
import hashlib,json,pathlib,sys,xml.etree.ElementTree as ET
H=pathlib.Path(__file__).resolve().parent; R=H.parents[1]
def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest()
def req(x,msg):
    if not x: raise RuntimeError(msg)
def main():
    m=json.loads((H/'freeze-manifest.json').read_text()); old=json.loads((H.parent/'stage400'/'freeze-manifest.json').read_text()); e=json.loads((H/'evidence-register.json').read_text()); reg=json.loads((H/'registry.json').read_text())
    paths=[R/'CMakeLists.txt',R/'validation/stage373/foundation-rescue-experiment.cpp']
    for d in ('src','include','tests','validation/platform','Unity'): paths.extend(p for p in (R/d).rglob('*') if p.is_file())
    paths.extend(p for p in (R/'validation').rglob('*') if p.is_file() and p.suffix in ('.initial','.journal','.expected'))
    req({p.relative_to(R).as_posix():sha(p) for p in set(paths)}==m['inputs'],'input mismatch')
    req(set(m['inputs'])==set(old['inputs']) and {p for p in m['inputs'] if m['inputs'][p]!=old['inputs'][p]}=={'src/engine.cpp','tests/structural_closure_disaster.cpp'},'unexpected baseline delta')
    req(e['manifest_sha256']==sha(H/'freeze-manifest.json') and m['registry_sha256']==sha(H/'registry.json'),'manifest/registry mismatch')
    for p,d in e['files'].items(): req(sha(H/p)==d,'evidence mismatch: '+p)
    for p in ('build.exit','ctest.exit','build-linked.exit','linked.exit','native-smoke.exit'): req((H/p).read_text().strip()=='0','nonzero exit: '+p)
    allnames={n for g in reg.values() for n in g}; passed=[]
    for p,count in e['reports'].items():
        cases=ET.parse(H/p).findall('.//testcase');req(len(cases)==count,'report count mismatch')
        for c in cases:
            req(c.get('status')=='run' and all(c.find(k) is None for k in ('failure','error','skipped')),'nonpassing case');passed.append(c.get('name'))
    req(len(passed)==len(set(passed))==16 and len(allnames)==390 and set(passed)<=allnames,'test inventory mismatch')
    req('populated route reset allocation-free PASS' in (H/'ctest.xml').read_text(),'route reset test marker missing')
    req('ALL_NATIVE_EXPORTS_PASS 231' in (H/'native-smoke.log').read_text(),'native smoke missing')
    print(json.dumps({'registered':390,'fresh_passed':16,'outstanding':374,'historical_passes_not_credited':True,'complete_native_gate':False,'full_fixture_replay':'NOT_RUN','windows_unity':'NOT_RUN'},indent=2))
if __name__=='__main__':
    try: main()
    except (RuntimeError,OSError,ValueError,KeyError,ET.ParseError) as ex: print(ex,file=sys.stderr);sys.exit(1)
