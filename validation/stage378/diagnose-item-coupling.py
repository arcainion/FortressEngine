"""Additional native ABI diagnostics. Accept current shared library path as argv[1].
No fixture outputs; public replay prefixes and controlled commands only.
"""
import ctypes as C, pathlib, struct, sys
root=pathlib.Path(__file__).resolve().parents[1]
d=C.CDLL(sys.argv[1]); P=C.c_void_p; U=C.c_uint32; I=C.c_int32; Q=C.c_uint64
class Command(C.Structure): _fields_=[('tick',U),('kind',I),('a',I),('b',I),('c',I)]
class Phase(C.Structure): _fields_=[(name,U) for name in ('water','magma','steam','rock','latent')]
class Tile(C.Structure): _fields_=[(name,I) for name in ('material','hardness','water','temperature','ore','designation','stairs')]
class Item(C.Structure): _fields_=[(name,I) for name in ('id','type','quantity','x','y','z','state','worker','destination')]
def fn(name,ret,args):
 f=getattr(d,name);f.restype=ret;f.argtypes=args;return f
replay=fn('df_replay',P,[P,U,C.POINTER(Command),I,U]); step=fn('df_step',I,[P,U]); destroy=fn('df_destroy',None,[P]); audit=fn('df_audit_logistics',I,[P]); phase=fn('df_get_phase_tile',I,[P,I,I,I,C.POINTER(Phase)]); tile=fn('df_get_tile',I,[P,I,I,I,C.POINTER(Tile)]); magma=fn('df_add_magma',I,[P,I,I,I]); add=fn('df_add_heat',I,[P,I,I,I]); cool=fn('df_remove_heat',I,[P,I,I,I]); drain=fn('df_drain_magma',I,[P,I,I,I]); itemheat=fn('df_get_item_enthalpy',I,[P,I,C.POINTER(U)]); stats=fn('df_get_structural_strength_stats',I,[P,C.POINTER(Q),C.POINTER(Q),C.POINTER(Q)]); copy=fn('df_copy_items',I,[P,C.POINTER(Item),I]); savesize=fn('df_save_size',I,[P,C.POINTER(U)]); save=fn('df_save',I,[P,P,U]); load=fn('df_load',P,[P,U]); thermal=fn('df_get_thermal_tile',I,[P,I,I,I,C.POINTER(U)])
# The three uint32 fields of DFThermalTile are energy, temperature, magma.
def snapshot(w):
 n=U();assert savesize(w,C.byref(n))==0; b=C.create_string_buffer(n.value);assert save(w,b,n)==0;return b.raw
def canonical(w):
 b=snapshot(w);q=load(b,len(b));assert q and snapshot(q)==b and audit(q)==0;destroy(q)
def fixture(stage,name):
 a=(root/stage/(name+'.initial')).read_bytes();j=(root/stage/(name+'.journal')).read_bytes();return a,list(struct.iter_unpack('<Iiiii',j[8:]))
def start(a,cmds,tick):
 cs=(Command*len(cmds))(*(Command(*c) for c in cmds));w=replay(a,len(a),cs,len(cmds),tick);assert w and audit(w)==0;return w
def phase_at(w,x,y,z):
 p=Phase();assert phase(w,x,y,z,C.byref(p))==0;return p
def temp(w,x,y,z):
 v=(U*3)();assert thermal(w,x,y,z,v)==0;return v[1]
def items(w):
 n=copy(w,None,0);v=(Item*n)();assert copy(w,v,n)==n;return list(v)
# Reproduce the failed trial with unheated single-unit magma at the destroyed bank.
a,c=fixture('stage378-fixtures','item_magma_industrial_disaster');w=start(a,[x for x in c if x[0]<94],94)
try:
 assert magma(w,8,7,4)==0 and step(w,1)==0 and audit(w)==0
 p=phase_at(w,8,7,4);print(f'UNCONTROLLED_SOLIDIFICATION tick=95 bank magma={p.magma} rock={p.rock}')
 assert p.rock==1 and p.magma==0
 for pos in [(7,7,4),(8,7,4)]:
  while phase_at(w,*pos).magma: assert drain(w,*pos)==0
  while temp(w,*pos)>330: assert cool(w,*pos)==0
 for _ in range(650):assert step(w,1)==0 and audit(w)==0
 t=Tile();assert tile(w,8,7,4,C.byref(t))==0
 p=phase_at(w,8,7,4);live=items(w);print(f'OBSTRUCTED_BANK tick=745 bank material={t.material} rock={p.rock} iron={[v.id for v in live if v.type==6]}')
 assert p.rock==1 and t.material==0 and any(v.id==5 and v.type==6 for v in live)
 canonical(w);print('SOLIDIFIED_OBSTRUCTION_REPRODUCED')
finally:destroy(w)
# Existing physical-bank fixture, activated with the new item mode before heating.
a,c=fixture('stage377-fixtures','strength_foundation');ix=next(i for i,x in enumerate(c) if x[1]==147)+1;c.insert(ix,(92,148,0,0,0));w=start(a,c,94)
try:
 f=Q();h=Q();k=Q();e=U();tick=94
 assert stats(w,C.byref(f),C.byref(h),C.byref(k))==0
 while not f.value and tick<104:
  for _ in range(10):assert add(w,8,7,4)==0
  assert step(w,1)==0 and audit(w)==0;tick+=1;assert stats(w,C.byref(f),C.byref(h),C.byref(k))==0
 assert f.value==1 and itemheat(w,1,C.byref(e))==0 and e.value>600
 live=items(w);assert {v.id for v in live}=={1,2}
 print(f'ITEM_STRENGTH_SALVAGE_PASS tick={tick} failures={f.value} salvagedBankEnthalpy={e.value} retainedUIDs=1,2')
 canonical(w)
finally:destroy(w)
