"""Replay each newly retained fixture through the compiled shared C ABI."""
import ctypes as c
import struct, sys
from pathlib import Path
lib=c.CDLL(sys.argv[1]); root=Path(__file__).resolve().parents[1]
u8=c.c_uint8; u32=c.c_uint32; i32=c.c_int32; ptr=c.c_void_p
class Command(c.Structure):
    _fields_=[('tick',u32),('kind',i32),('a',i32),('b',i32),('c',i32)]
lib.df_load.argtypes=[c.POINTER(u8),u32];lib.df_load.restype=ptr
lib.df_replay.argtypes=[c.POINTER(u8),u32,c.POINTER(Command),i32,u32];lib.df_replay.restype=ptr
lib.df_save_size.argtypes=[ptr,c.POINTER(u32)];lib.df_save_size.restype=i32
lib.df_save.argtypes=[ptr,c.POINTER(u8),u32];lib.df_save.restype=i32
lib.df_audit_logistics.argtypes=[ptr];lib.df_audit_logistics.restype=i32
lib.df_destroy.argtypes=[ptr];lib.df_destroy.restype=None
lib.df_feature_version.restype=u32
assert lib.df_feature_version()==170
for path in sorted(p for p in root.rglob('*.initial') if 'stage386' not in p.parts):
    initial=path.read_bytes(); expected=path.with_suffix('.expected').read_bytes(); journal=path.with_suffix('.journal').read_bytes()
    tick,n=struct.unpack_from('<II',journal); assert len(journal)==8+20*n
    a=(u8*len(initial)).from_buffer_copy(initial); b=(u8*len(expected)).from_buffer_copy(expected)
    commands=(Command*n).from_buffer_copy(journal[8:])
    for world in (lib.df_replay(a,len(initial),commands,n,tick),lib.df_load(b,len(expected))):
        assert world
        try:
            size=u32(); assert lib.df_save_size(world,c.byref(size))==0
            data=(u8*size.value)(); assert lib.df_save(world,data,size)==0
            assert bytes(data)==expected and lib.df_audit_logistics(world)==0
        finally: lib.df_destroy(world)
    print('PASS',path.name,'tick',tick,'commands',n)
assert len([p for p in root.rglob('*.initial') if 'stage386' not in p.parts])==290
print('INHERITED_RETAINED_REPLAY_PASS 290/290')
