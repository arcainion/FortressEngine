#!/usr/bin/env python3
"""Generate an independent reference from Git objects and CI-created fixtures."""
import io, subprocess, sys
from pathlib import Path
from contract import *
ROOT=Path(__file__).resolve().parents[2]
def git(*args): return subprocess.check_output(['git','-C',str(ROOT),*args])
def tree(ref,*paths):
    out={}
    for line in git('ls-tree','-rz',ref,'--',*paths).split(b'\0'):
        if not line: continue
        header,name=line.split(b'\t',1);mode,kind,blob=header.decode().split()
        require(kind=='blob' and mode in ('100644','100755'),'Unexpected Git entry')
        out[name.decode()]=blob
    return out
def hashes(blobs):
    keys=list(dict.fromkeys(blobs.values()))
    data=subprocess.check_output(['git','-C',str(ROOT),'cat-file','--batch'],input=('\n'.join(keys)+'\n').encode())
    f=io.BytesIO(data);accepted={}
    for key in keys:
        header=f.readline().decode().split()
        require(len(header)==3 and header[:2]==[key,'blob'],'Git object read failed')
        size=int(header[2]);b=f.read(size)
        require(len(b)==size and f.read(1)==b'\n','Truncated Git object')
        options={sha(b)}
        if b'\0' not in b:
            try: b.decode('utf-8')
            except UnicodeError: pass
            else: options.add(sha(b.replace(b'\r\n',b'\n').replace(b'\n',b'\r\n')))
        accepted[key]=sorted(options)
    require(not f.read(1),'Git batch trailing bytes')
    return {p:accepted[b] for p,b in blobs.items()}
def main(directory):
    head=git('rev-parse','HEAD').decode().strip()
    require(subprocess.run(['git','-C',str(ROOT),'merge-base','--is-ancestor',BASE,head]).returncode==0,'Invalid ancestry')
    base=tree(BASE,*PATHS);require(tree(head,*PATHS)==base,'Production inventory changed')
    require(base['src/engine.cpp']==ENGINE and base['tests/physical_bridge_atomic.cpp']==PORTABILITY,'Candidate identity changed')
    allv=tree(BASE,'validation')
    fixtures={p:b for p,b in allv.items() if p.endswith(('.initial','.journal','.expected'))}
    require(fixtures=={p:b for p,b in tree(head,'validation').items() if p.endswith(('.initial','.journal','.expected'))},'Fixture inventory changed')
    initial={p for p in fixtures if p.endswith('.initial')}
    require(len(initial)==433 and len(fixtures)==1299 and all(p[:-8]+s in fixtures for p in initial for s in ('.journal','.expected')),'Fixture triples incomplete')
    probes={p:b for p,b in allv.items() if p.endswith(('.cpp','.h','.hpp','.py')) and p!=EXTRA[1]}
    head_validation=tree(head,'validation')
    require(all(head_validation.get(p)==b for p,b in probes.items()),'Frozen probe dependency changed')
    extras=tree(head,*EXTRA);require(set(extras)==set(EXTRA),'Harness inventory incomplete')
    blobs={**base,**fixtures,**probes,**extras}
    registry=obj(git('show',BASE+':validation/stage471/registry.json'))
    tests=[n for g in registry.values() for n in g]
    require(len(tests)==len(set(tests))==589,'CTest inventory changed')
    directory=Path(directory)
    boundary={name:sha((directory/name).read_bytes()) for name in BOUNDARIES}
    require(boundary==obj((directory/'boundary-fixtures-sha256.json').read_bytes()),'CI fixture hash disagreement')
    ref={'version':VERSION,'baseline':BASE,'checkout':head,'engine':ENGINE,'portability':PORTABILITY,
         'blobs':blobs,'hashes':hashes(blobs),'fixtures':sorted(p[len('validation/'):] for p in initial),
         'tests':sorted(tests),'boundaries':boundary,'licensedUnity':'NOT_RUN'}
    (directory/'frozen-reference.json').write_text(json.dumps(ref,sort_keys=True,indent=2)+'\n',encoding='utf-8')
    print(f'PASS frozen reference inputs={len(blobs)} tests=589 fixtures=433 boundaries=10; licensed Unity NOT_RUN')
if __name__=='__main__': main(sys.argv[1])
