"""Feature 109/110 differential replay, new-mode rejection and opt-in large disaster checks."""
import ctypes as C
import hashlib
import importlib.util
from pathlib import Path
import struct
import sys
spec=importlib.util.spec_from_file_location('replay_helpers',Path(__file__).with_name('fe317-compare-replay.py'))
h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
old,new=[h.engine(p) for p in sys.argv[1:]]
assert (old.df_feature_version(),new.df_feature_version())==(109,110)
print('ABI 1, feature versions',old.df_feature_version(),new.df_feature_version())
for lib in (old,new):
    lib.df_load.argtypes=[C.c_void_p,C.c_uint32];lib.df_load.restype=C.c_void_p

def fixture(source):
    initial=source.read_bytes();expected=source.with_suffix('.expected').read_bytes();raw=source.with_suffix('.journal').read_bytes();tick,count=struct.unpack_from('<II',raw)
    assert len(raw)==8+count*20
    rows=list(struct.iter_unpack('<Iiiii',raw[8:]));commands=(h.Command*count)(*(h.Command(*r) for r in rows));return initial,expected,tick,commands,rows

root=Path(__file__).parent
historic={}
for directory in sorted(root.glob('stage3*-fixtures')):
    if directory.name=='stage323-fixtures': continue
    for source in directory.glob('*.initial'):historic[source.stem]=source
for name,source in sorted(historic.items()):
    initial,expected,tick,commands,rows=fixture(source)
    a=h.replay(old,initial,commands,tick);b=h.replay(new,initial,commands,tick)
    assert a==b==expected, name
    print(f'{name}: {len(commands)} commands, {tick} ticks, historical exact PASS')
for source in sorted((root/'stage323-fixtures').glob('*.initial')):
    initial,expected,tick,commands,rows=fixture(source)
    assert h.replay(new,initial,commands,tick)==expected
    if any(c.kind==102 for c in commands):
        w=old.df_replay(C.create_string_buffer(initial),len(initial),commands,len(commands),tick)
        if w: old.df_destroy(w);raise AssertionError('legacy accepted command 102')
        assert not old.df_load(C.create_string_buffer(expected),len(expected))
        assert struct.unpack_from('<I',expected,4)[0]==76
        w=new.df_load(C.create_string_buffer(expected),len(expected));assert w;new.df_destroy(w)
        print(f'{source.stem}: {len(commands)} commands, {tick} ticks, SHA256={hashlib.sha256(expected).hexdigest()}, exact replay/load and legacy rejection PASS')
    else:
        assert h.replay(old,initial,commands,tick)==expected
        print(f'{source.stem}: {len(commands)} commands, {tick} ticks, legacy control exact PASS')
# Requalify actual 512-worker wet disasters with the new activation command.
# For these fixtures immediate neighbors suffice, so the new outer wrapper
# should be the only authoritative change.
for source in sorted((root/'stage322-fixtures').glob('wet_*.initial')):
    initial,expected,tick,commands,rows=fixture(source)
    idx=next(i for i,r in enumerate(rows) if r[1]==101)
    rows.insert(idx+1,(0,102,0,0,0));commands=(h.Command*len(rows))(*(h.Command(*r) for r in rows))
    result=h.replay(new,initial,commands,tick)
    assert struct.unpack_from('<II',result,4)==(76,len(expected)) and result[12:-4]==expected
    assert h.replay(new,initial,commands,tick)==result
    print(f'{source.stem}: extended mode {len(rows)} commands, {tick} ticks, unchanged inner payload and exact repeated replay PASS')
