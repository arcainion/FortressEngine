"""Compare pre-repair saturation workloads, not checkpoint equivalence between opt-in modes."""
import importlib.util,struct,time,statistics,sys
from pathlib import Path
root=Path(__file__).parent
spec=importlib.util.spec_from_file_location('helpers',root/'fe317-compare-replay.py');h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
libs=[h.engine(p) for p in sys.argv[1:]]
assert [lib.df_feature_version() for lib in libs]==[127,128]
for name in ('cooled_access_stress','cooled_access_1000'):
 source=root/'stage341-fixtures'/name
 initial=source.with_suffix('.initial').read_bytes()
 raw=source.with_suffix('.journal').read_bytes()
 rows=[r for r in struct.iter_unpack('<Iiiii',raw[8:]) if r[0]<25]
 cmds=[]
 for mode in range(2):
  selected=[r for r in rows if mode or r[1]!=113];cmds.append((h.Command*len(selected))(*(h.Command(*r) for r in selected)))
 # Warm-up and five paired trials; output includes replay, audit, save and destroy.
 ref=[h.replay(lib,initial,cmd,25) for lib,cmd in zip(libs,cmds)]
 times=[[],[]]
 for trial in range(5):
  for mode in ((0,1) if trial%2==0 else (1,0)):
   start=time.perf_counter();result=h.replay(libs[mode],initial,cmds[mode],25);times[mode].append((time.perf_counter()-start)*1000);assert result==ref[mode]
 print(f'{name}: ms legacy={times[0]} cooled={times[1]} median={statistics.median(times[0]):.3f}/{statistics.median(times[1]):.3f}')
