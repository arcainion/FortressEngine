"""Compare complete full-tick workloads on exactly the same canonical fixture."""
import ctypes as c
from pathlib import Path
import statistics as st
import sys,time
P=Path(__file__).parent/'fixtures'/'thermal_population_1000.initial'
initial=P.read_bytes(); expected=P.with_suffix('.expected').read_bytes()
U8=c.c_uint8; U32=c.c_uint32; I32=c.c_int32; Ptr=c.c_void_p
class Dwarf(c.Structure):
    _fields_=[(k,I32) for k in 'id x y z food drink sleep social work health stamina mood stress mining crafting farming activity'.split()]
class Env(c.Structure):
    pass

def configure(path):
    l=c.CDLL(path)
    for name,args,result in [('df_load',[c.POINTER(U8),U32],Ptr),('df_destroy',[Ptr],None),('df_step',[Ptr,U32],I32),('df_save_size',[Ptr,c.POINTER(U32)],I32),('df_save',[Ptr,c.POINTER(U8),U32],I32),('df_copy_dwarves',[Ptr,c.POINTER(Dwarf),I32],I32),('df_feature_version',[],U32)]:
        fn=getattr(l,name); fn.argtypes=args; fn.restype=result
    return l

def sample(l):
    buf=(U8*len(initial)).from_buffer_copy(initial); w=l.df_load(buf,len(buf)); assert w
    workers=(Dwarf*1000)(); assert l.df_copy_dwarves(w,workers,1000)==1000
    before=[(d.x,d.y,d.z) for d in workers]; moved=set(); times=[]
    try:
        for tick in range(20):
            start=time.perf_counter_ns(); assert l.df_step(w,1)==0; times.append((time.perf_counter_ns()-start)/1e6)
            assert l.df_copy_dwarves(w,workers,1000)==1000
            moved.update(d.id for d,pos in zip(workers,before) if (d.x,d.y,d.z)!=pos)
        length=U32();assert l.df_save_size(w,c.byref(length))==0; out=(U8*length.value)();assert l.df_save(w,out,length.value)==0;assert bytes(out)==expected
        return times,len(moved),min(d.health for d in workers)
    finally:l.df_destroy(w)
libs=[configure(p) for p in sys.argv[1:]]; assert [l.df_feature_version() for l in libs]==[168,169]
runs={168:[],169:[]}
for r in range(7):
    for l in (libs if r%2==0 else libs[::-1]):
        ts,moved,hp=sample(l); f=l.df_feature_version();runs[f].append(st.mean(ts));print(f'feature={f} run={r+1} mean_tick_ms={st.mean(ts):.4f} workers_moved_at_least_once={moved}/1000 minimum_final_health={hp} expected_bytes=PASS')
for f,a in runs.items(): print(f'feature={f} median_run_mean_tick_ms={st.median(a):.4f}')
