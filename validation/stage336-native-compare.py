"""Compare actual feature 122/123 shared libraries against all recorded fixtures."""
import ctypes as C
import importlib.util
from pathlib import Path
import struct,sys
root=Path(__file__).parent
spec=importlib.util.spec_from_file_location('replay_helpers',root/'fe317-compare-replay.py')
h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
old,new=[h.engine(p) for p in sys.argv[1:]]
assert (old.df_feature_version(),new.df_feature_version())==(122,123)
fixtures={}
for directory in sorted(root.glob('stage3*-fixtures')):
    if directory.name=='stage336-fixtures':continue
    for source in directory.glob('*.initial'):fixtures[source.stem]=source
for name,source in sorted(fixtures.items()):
    initial=source.read_bytes();expected=source.with_suffix('.expected').read_bytes();raw=source.with_suffix('.journal').read_bytes();tick,count=struct.unpack_from('<II',raw)
    assert len(raw)==8+count*20
    commands=(h.Command*count)(*(h.Command(*r) for r in struct.iter_unpack('<Iiiii',raw[8:])))
    assert h.replay(old,initial,commands,tick)==h.replay(new,initial,commands,tick)==expected,name
    print(f'{name}: {count} commands {tick} ticks exact PASS')
print(f'{len(fixtures)} unique cross-version fixtures exact PASS')
# Requalify the large hydraulic disaster workload with the extended mode active.
for source in sorted((root/'stage322-fixtures').glob('wet_*.initial')):
    initial=source.read_bytes();expected=source.with_suffix('.expected').read_bytes();raw=source.with_suffix('.journal').read_bytes();tick,count=struct.unpack_from('<II',raw)
    rows=list(struct.iter_unpack('<Iiiii',raw[8:]));idx=next(i for i,r in enumerate(rows) if r[1]==101)
    rows.insert(idx+1,(0,102,0,0,0));commands=(h.Command*len(rows))(*(h.Command(*r) for r in rows))
    a=h.replay(old,initial,commands,tick);b=h.replay(new,initial,commands,tick)
    assert a==b and struct.unpack_from('<II',b,4)==(76,len(expected)) and b[12:-4]==expected
    print(f'{source.stem}: extended activation, {tick} ticks, cross-version exact PASS')
# Both releases must restore the previously failing active rescue frontier.
active=(root/'stage325-fixtures'/'three_actual_structures_active.expected').read_bytes()
for lib in (old,new):
    lib.df_load.argtypes=[C.c_void_p,C.c_uint32];lib.df_load.restype=C.c_void_p
    w=lib.df_load(C.create_string_buffer(active),len(active))
    assert w and lib.df_audit_logistics(w)==0
    size=C.c_uint32();assert lib.df_save_size(w,C.byref(size))==0
    result=C.create_string_buffer(size.value);assert lib.df_save(w,result,size.value)==0 and result.raw==active
    lib.df_destroy(w)
print('active three-structure checkpoint: both versions restore byte-identically PASS')


# The new mode changes admission behavior deliberately. Compare new fixtures
# to their exact recorded final checkpoints and require old replay rejection.
for source in sorted((root/'stage336-fixtures').glob('*.initial')):
    initial=source.read_bytes();expected=source.with_suffix('.expected').read_bytes();raw=source.with_suffix('.journal').read_bytes();tick,count=struct.unpack_from('<II',raw)
    assert len(raw)==8+20*count
    commands=(h.Command*count)(*(h.Command(*r) for r in struct.iter_unpack('<Iiiii',raw[8:])))
    assert h.replay(new,initial,commands,tick)==expected,source.stem
    assert not old.df_replay(C.create_string_buffer(initial),len(initial),commands,count,tick),source.stem
    print(f'{source.stem}: {count} commands {tick} ticks exact, old mode rejected PASS')
