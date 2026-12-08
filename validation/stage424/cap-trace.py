import ctypes as C
from pathlib import Path
import struct, sys
lib=C.CDLL(str(Path(sys.argv[1]).resolve()));lib.df_load.argtypes=[C.c_void_p,C.c_uint32];lib.df_load.restype=C.c_void_p
for s in ['df_enable_structural_nutrition_reservations','df_enable_survivable_bridge_recovery','df_destroy']:
 getattr(lib,s).argtypes=[C.c_void_p]
lib.df_step.argtypes=[C.c_void_p,C.c_uint32];lib.df_save_size.argtypes=[C.c_void_p,C.POINTER(C.c_uint32)];lib.df_save.argtypes=[C.c_void_p,C.c_void_p,C.c_uint32]
class Item(C.Structure):_fields_=[(i,C.c_int32) for i in 'id type quantity x y z state worker destination'.split()]
class Dwarf(C.Structure):_fields_=[(i,C.c_int32) for i in 'id x y z food drink sleep social work health stamina mood stress mining crafting farming activity'.split()]
lib.df_copy_items.argtypes=[C.c_void_p,C.POINTER(Item),C.c_int32];lib.df_copy_dwarves.argtypes=[C.c_void_p,C.POINTER(Dwarf),C.c_int32]
b=Path('validation/stage423/fixtures/fair_exchange.initial').read_bytes();buf=C.create_string_buffer(b)
for mode in ['old','nutrition','new']:
 w=lib.df_load(buf,len(b));assert w
 if mode!='old':assert not lib.df_enable_structural_nutrition_reservations(w)
 if mode=='new':assert not lib.df_enable_survivable_bridge_recovery(w)
 print(mode)
 for t in range(100):
  if t%5==0:
   n=C.c_uint32();assert not lib.df_save_size(w,C.byref(n));cp=C.create_string_buffer(n.value);assert not lib.df_save(w,cp,n.value)
   cnt=struct.unpack_from('<I',cp.raw,12)[0];off=16+12*cnt+28+24;count=struct.unpack_from('<I',cp.raw,off)[0];own=dict(struct.iter_unpack('<ii',cp.raw[off+4:off+4+count*8]));
   ds=(Dwarf*2)();lib.df_copy_dwarves(w,ds,2);nn=lib.df_copy_items(w,None,0);it=(Item*nn)();lib.df_copy_items(w,it,nn)
   print(t,'positions',[(d.x,d.y,d.z,d.activity) for d in ds],'hauls',[(i.id,i.type,i.state,i.worker,i.destination) for i in it if i.state in (1,2)],'free donor',[(a,v) for a,v in own.items() if not any(i.x+12*i.y+96*i.z==a for i in it)],'exchange',304 in own)
  assert not lib.df_step(w,1)
 lib.df_destroy(w)
