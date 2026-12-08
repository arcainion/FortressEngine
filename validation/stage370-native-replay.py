"""Replay retained feature-132 vertical, feature-133 stacked and feature-134 mixed fixtures through the actual shared library."""
import ctypes as C
import importlib.util
from pathlib import Path
import struct,sys
root=Path(__file__).parent
spec=importlib.util.spec_from_file_location('replay_helpers',root/'fe317-compare-replay.py')
h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
lib=h.engine(sys.argv[1]);assert lib.df_feature_version()==157
lib.df_enable_stacked_access.argtypes=[C.c_void_p];lib.df_enable_stacked_access.restype=C.c_int32
assert lib.df_enable_stacked_access(None)==-1
lib.df_enable_mixed_level_access.argtypes=[C.c_void_p];lib.df_enable_mixed_level_access.restype=C.c_int32
assert lib.df_enable_mixed_level_access(None)==-1
lib.df_enable_extended_approach.argtypes=[C.c_void_p];lib.df_enable_extended_approach.restype=C.c_int32
assert lib.df_enable_extended_approach(None)==-1
lib.df_enable_complete_prefix_access.argtypes=[C.c_void_p];lib.df_enable_complete_prefix_access.restype=C.c_int32
assert lib.df_enable_complete_prefix_access(None)==-1
lib.df_enable_indexed_prefix_access.argtypes=[C.c_void_p];lib.df_enable_indexed_prefix_access.restype=C.c_int32
assert lib.df_enable_indexed_prefix_access(None)==-1
lib.df_enable_stair_reconstruction.argtypes=[C.c_void_p];lib.df_enable_stair_reconstruction.restype=C.c_int32
assert lib.df_enable_stair_reconstruction(None)==-1
lib.df_enable_reconstruction_policy.argtypes=[C.c_void_p];lib.df_enable_reconstruction_policy.restype=C.c_int32
assert lib.df_enable_reconstruction_policy(None)==-1
lib.df_enable_operational_demolition.argtypes=[C.c_void_p];lib.df_enable_operational_demolition.restype=C.c_int32
assert lib.df_enable_operational_demolition(None)==-1
lib.df_enable_production_demolition.argtypes=[C.c_void_p];lib.df_enable_production_demolition.restype=C.c_int32
assert lib.df_enable_production_demolition(None)==-1
count=0
for directory in (root/'stage345-fixtures',root/'stage346-fixtures',root/'stage347-fixtures',root/'stage348-fixtures',root/'stage349-fixtures',root/'stage350-fixtures',root/'stage351-fixtures',root/'stage352-fixtures',root/'stage353-fixtures',root/'stage354-fixtures',root/'stage355-fixtures',root/'stage356-fixtures',root/'stage357-fixtures',root/'stage358-fixtures',root/'stage359-fixtures',root/'stage360-fixtures',root/'stage361-fixtures',root/'stage362-fixtures',root/'stage363-fixtures',root/'stage364-fixtures',root/'stage365-fixtures',root/'stage366-fixtures',root/'stage367-fixtures',root/'stage368-fixtures',root/'stage369-fixtures',root/'stage370-fixtures'):
 for source in sorted(directory.glob('*.initial')):
    initial=source.read_bytes();expected=source.with_suffix('.expected').read_bytes();raw=source.with_suffix('.journal').read_bytes();tick,n=struct.unpack_from('<II',raw)
    assert len(raw)==8+n*20
    commands=(h.Command*n)(*(h.Command(*r) for r in struct.iter_unpack('<Iiiii',raw[8:])))
    assert h.replay(lib,initial,commands,tick)==expected,source.stem
    count+=1;print(f'{source.stem}: {n} commands {tick} ticks byte-identical PASS',flush=True)
print(f'{count} native-library fixtures PASS; ABI 1, feature 157')
