"""Resume timed-out consumer qualification, preserving exact fixture paths."""
import ctypes as C, importlib.util, struct, sys
from pathlib import Path
root=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('helper',root/'fe317-compare-replay.py'); mod=importlib.util.module_from_spec(spec);spec.loader.exec_module(mod)
lib=mod.engine(sys.argv[1]);assert lib.df_feature_version()==159
lib.df_load.argtypes=[C.c_void_p,C.c_uint32];lib.df_load.restype=C.c_void_p
paths={p.relative_to(root).as_posix():p for p in root.rglob('*.initial')};assert len(paths)==246
passed=[l[5:] for l in Path(sys.argv[2]).read_text().splitlines() if l.startswith('PASS ')];assert len(passed)==len(set(passed)) and set(passed)<=paths.keys()
remain=sorted(paths.keys()-set(passed));start=int(sys.argv[3]) if len(sys.argv)>3 else 0;count=int(sys.argv[4]) if len(sys.argv)>4 else len(remain)
for name in remain[start:start+count]:
 p=paths[name];initial=p.read_bytes();expected=p.with_suffix('.expected').read_bytes();j=p.with_suffix('.journal').read_bytes();tick,n=struct.unpack_from('<II',j);assert len(j)==8+20*n
 cmds=(mod.Command*n)(*(mod.Command(*r) for r in struct.iter_unpack('<Iiiii',j[8:])))
 assert mod.replay(lib,initial,cmds,tick)==expected,name
 w=lib.df_load(C.create_string_buffer(expected),len(expected));assert w,name
 try:
  assert lib.df_audit_logistics(w)==0,name
  size=C.c_uint32();assert lib.df_save_size(w,C.byref(size))==0 and size.value==len(expected),name
  b=C.create_string_buffer(size.value);assert lib.df_save(w,b,size.value)==0 and b.raw==expected,name
 finally:lib.df_destroy(w)
 print('PASS '+name,flush=True)
