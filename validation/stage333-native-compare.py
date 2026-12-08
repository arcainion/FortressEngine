"""Compare actual feature 119/120 shared libraries against all recorded fixtures."""
import ctypes as C
import importlib.util
from pathlib import Path
import struct,sys
root=Path(__file__).parent
spec=importlib.util.spec_from_file_location('replay_helpers',root/'fe317-compare-replay.py')
h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
old,new=[h.engine(p) for p in sys.argv[1:]]
assert (old.df_feature_version(),new.df_feature_version())==(119,120)
fixtures={}
for directory in sorted(root.glob('stage3*-fixtures')):
    for source in directory.glob('*.initial'):fixtures[source.stem]=source
for name,source in sorted(fixtures.items()):
    initial=source.read_bytes();expected=source.with_suffix('.expected').read_bytes();raw=source.with_suffix('.journal').read_bytes();tick,count=struct.unpack_from('<II',raw)
    assert len(raw)==8+count*20
    commands=(h.Command*count)(*(h.Command(*r) for r in struct.iter_unpack('<Iiiii',raw[8:])))
    if struct.unpack_from('<I',initial,4)[0]==82 or any(r[1]==108 for r in struct.iter_unpack('<Iiiii',raw[8:])):
        assert h.replay(new,initial,commands,tick)==expected,name
        assert not old.df_replay(C.create_string_buffer(initial),len(initial),commands,count,tick),name
        old.df_load.argtypes=[C.c_void_p,C.c_uint32];old.df_load.restype=C.c_void_p
        assert not old.df_load(C.create_string_buffer(expected),len(expected)),name
        print(f'{name}: new mode exact PASS; legacy journal and save rejection PASS')
        continue
    assert h.replay(old,initial,commands,tick)==h.replay(new,initial,commands,tick)==expected,name
    print(f'{name}: {count} commands {tick} ticks exact PASS')
print(f'{len(fixtures)} unique fixtures exact PASS (new-mode fixtures distinguished above)')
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

for name in ('three_actual_structures','three_actual_structures_active'):
    source=root/'stage325-fixtures'/(name+'.initial')
    initial=source.read_bytes();expected=source.with_suffix('.expected').read_bytes();raw=source.with_suffix('.journal').read_bytes();tick,count=struct.unpack_from('<II',raw)
    rows=list(struct.iter_unpack('<Iiiii',raw[8:]));idx=next(i for i,r in enumerate(rows) if r[1]==102)
    rows[idx+1:idx+1]=[(0,k,0,0,0) for k in range(103,109)]
    commands=(h.Command*len(rows))(*(h.Command(*r) for r in rows))
    result=h.replay(new,initial,commands,tick)
    # This verifies full integrated journal execution with all modes active,
    # not that access excavation occurs in the historical fixture.
    inner=result
    for version in range(82,76,-1):
        magic,v,length=struct.unpack_from('<III',inner);assert magic==0x46534644 and v==version
        inner=inner[-length-4:-4]
    assert inner==expected
    print(f'{name}: dynamic-enabled replay {tick} ticks audit and inner payload exact PASS; save bytes {len(result)}')
    w=new.df_load(C.create_string_buffer(result),len(result));assert w and new.df_audit_logistics(w)==0
    size=C.c_uint32();assert new.df_save_size(w,C.byref(size))==0
    b=C.create_string_buffer(size.value);assert new.df_save(w,b,size.value)==0 and b.raw==result
    new.df_destroy(w)
    out=root/'stage333-fixtures'/('dynamic_enabled_'+name)
    out.with_suffix('.initial').write_bytes(initial)
    out.with_suffix('.expected').write_bytes(result)
    out.with_suffix('.journal').write_bytes(struct.pack('<II',tick,len(rows))+b''.join(struct.pack('<Iiiii',*r) for r in rows))
