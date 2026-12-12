#!/usr/bin/env python3
"""Export public frozen-input hash reference for an offline evidence audit.
No locally submitted platform evidence is read or uploaded."""
import importlib.util, json, subprocess, sys
from pathlib import Path
p=Path(__file__).resolve().parents[1]/'stage539/audit-platform-evidence.py'
spec=importlib.util.spec_from_file_location('stage539_audit',p)
a=importlib.util.module_from_spec(spec);spec.loader.exec_module(a)
CANDIDATE='51bb3c60a4765a60ef78693e8075cdbce71504fd'
blobs,fixtures=a.accepted_inputs()
head=a.tree(CANDIDATE,*a.PATHS,*a.EXTRA)
head.update({p:b for p,b in a.tree(CANDIDATE,'validation').items() if p.endswith(('.initial','.journal','.expected'))})
a.require(head==blobs,'Candidate frozen inputs differ')
a.require(subprocess.run(['git','-C',str(a.ROOT),'merge-base','--is-ancestor',a.HARNESS,CANDIDATE]).returncode==0,'Candidate ancestry differs')
registry=a.json_unique(a.git('show',a.BASE+':validation/stage471/registry.json'))
tests=sorted({n for g in registry.values() for n in g})
a.require(len(tests)==589 and len(blobs)==1560,'Frozen inventory differs')
ref={'version':a.VERSION,'baseline':a.BASE,'harness':a.HARNESS,'candidate':CANDIDATE,'source_blob':a.ENGINE,'portability_blob':a.PORTABILITY,'blobs':blobs,'hashes':{p:sorted(h) for p,h in a.hashes_for(blobs).items()},'fixtures':sorted(fixtures),'tests':tests}
Path(sys.argv[1]).write_text(json.dumps(ref,sort_keys=True,indent=2)+'\n',encoding='utf-8')
print('PASS Stage540 frozen reference inputs=1560 tests=589 fixtures=433; no user evidence accessed')
