"""Verify hydraulic journals with the native feature-109 library and reject them in feature 108."""
import ctypes as C
import hashlib
import importlib.util
from pathlib import Path
import struct
import sys
spec = importlib.util.spec_from_file_location('replay_helpers', Path(__file__).with_name('fe317-compare-replay.py'))
helper = importlib.util.module_from_spec(spec)
spec.loader.exec_module(helper)
old, new = [helper.engine(p) for p in sys.argv[2:]]
assert old.df_feature_version() == 108 and new.df_feature_version() == 109
print('Native feature versions:',old.df_feature_version(),new.df_feature_version())
for source in sorted(Path(sys.argv[1]).glob('wet_*.initial')):
    initial=source.read_bytes()
    expected=source.with_suffix('.expected').read_bytes()
    raw=source.with_suffix('.journal').read_bytes()
    tick,count=struct.unpack_from('<II',raw)
    commands=(helper.Command*count)(*(helper.Command(*row) for row in struct.iter_unpack('<Iiiii',raw[8:])))
    assert any(c.kind==101 for c in commands)
    assert helper.replay(new,initial,commands,tick)==expected
    # New opt-in journal must not silently execute on the previous engine.
    world=old.df_replay(C.create_string_buffer(initial),len(initial),commands,count,tick)
    if world: old.df_destroy(world);raise AssertionError('legacy engine accepted new journal')
    for lib in (old,new):
        lib.df_load.argtypes=[C.c_void_p,C.c_uint32];lib.df_load.restype=C.c_void_p
    w=new.df_load(C.create_string_buffer(expected),len(expected));assert w;new.df_destroy(w)
    assert not old.df_load(C.create_string_buffer(expected),len(expected))
    print(f'{source.stem}: {count} commands, {tick} ticks, SHA256={hashlib.sha256(expected).hexdigest()}, exact replay/load and legacy rejection PASS')
