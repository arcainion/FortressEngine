"""Paired native replays, including serialization and ownership audit."""
import ctypes as C, importlib.util, struct, sys, time, statistics
from pathlib import Path
root=Path(__file__).parent
spec=importlib.util.spec_from_file_location('replay_helpers',root/'fe317-compare-replay.py');h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
libs=[h.engine(p) for p in sys.argv[1:]]
for folder,name in [('stage337-fixtures','frontier_compaction'),('stage336-fixtures','durable_access_saturation'),('stage337-fixtures','triple_subsystem_interruption')]:
 p=root/folder/(name+'.initial');initial=p.read_bytes();expected=p.with_suffix('.expected').read_bytes();raw=p.with_suffix('.journal').read_bytes();tick,count=struct.unpack_from('<II',raw);cmd=(h.Command*count)(*(h.Command(*r) for r in struct.iter_unpack('<Iiiii',raw[8:])))
 times=[[],[]]
 for trial in range(5):
  for i in (range(2) if trial%2==0 else (1,0)):
   start=time.perf_counter();actual=h.replay(libs[i],initial,cmd,tick);times[i].append((time.perf_counter()-start)*1000);assert actual==expected
 med=[statistics.median(t) for t in times];print(f'{name}: {med[0]:.3f} ms -> {med[1]:.3f} ms ({100*(med[1]/med[0]-1):+.2f}%), 5 paired trials, exact PASS; raw={times}')
