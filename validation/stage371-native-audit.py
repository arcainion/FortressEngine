"""Independent ABI identity and public mode incompatibility verification."""
import ctypes as C, pathlib, sys, subprocess, importlib.util
root=pathlib.Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location('helpers',root/'fe317-compare-replay.py'); h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
lib=h.engine(sys.argv[1]); assert lib.df_feature_version()==157
class Config(C.Structure): _fields_=[('width',C.c_int32),('height',C.c_int32),('levels',C.c_int32),('dwarves',C.c_int32),('seed',C.c_uint32)]
lib.df_create.argtypes=[C.POINTER(Config)];lib.df_create.restype=C.c_void_p
for name in ['df_enable_populated_structural','df_enable_populated_thermal','df_enable_unrestricted_hydrology','df_journal_begin','df_journal_count']:
 f=getattr(lib,name);f.argtypes=[C.c_void_p];f.restype=C.c_int32
def snap(w):
 n=C.c_uint32();assert lib.df_save_size(w,C.byref(n))==0;out=C.create_string_buffer(n.value);assert lib.df_save(w,out,n.value)==0;return out.raw
for first,second in [('structural','thermal'),('thermal','structural')]:
 w=lib.df_create(C.byref(Config(16,16,8,1,42)));assert w
 try:
  assert lib.df_journal_begin(w)==0
  if first=='thermal':assert lib.df_enable_unrestricted_hydrology(w)==0
  assert getattr(lib,'df_enable_populated_'+first)(w)==0
  before=snap(w); count=lib.df_journal_count(w)
  result=getattr(lib,'df_enable_populated_'+second)(w);assert result==-2 and snap(w)==before and lib.df_journal_count(w)==count
  assert lib.df_audit_logistics(w)==-1  # audit mode not enabled in these deliberately minimal worlds
  lib.df_load.argtypes=[C.c_void_p,C.c_uint32];lib.df_load.restype=C.c_void_p
  data=C.create_string_buffer(before); copy=lib.df_load(data,len(before));assert copy
  try: assert snap(copy)==before
  finally:lib.df_destroy(copy)
  print(f'{first} -> {second}: rejected {result}; unchanged checkpoint and journal; canonical restoration PASS (logistics audit not enabled)')
 finally:lib.df_destroy(w)
expected=set((root/'stage370-native-exports.txt').read_text().splitlines()); exports=set((root/'stage371-native-exports.txt').read_text().splitlines());assert exports==expected and len(exports)==213
for e in exports:assert getattr(lib,e)
print('ABI 1, feature 157, all 213 native exports retained and resolved; no mode incompatibility bypass')
