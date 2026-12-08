"""Qualify every retained fixture path against the v3d.82 production library."""
import ctypes as C, pathlib, importlib.util, sys, struct, concurrent.futures
root=pathlib.Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location('helpers',root/'fe317-compare-replay.py'); h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
libpath=sys.argv[1]; log=root/'stage382/replay.log'
def one(p):
    lib=h.engine(libpath); assert lib.df_feature_version()==166
    initial=p.read_bytes(); expected=p.with_suffix('.expected').read_bytes(); raw=p.with_suffix('.journal').read_bytes(); tick,n=struct.unpack_from('<II',raw);assert len(raw)==8+n*20
    cmds=(h.Command*n)(*(h.Command(*row) for row in struct.iter_unpack('<Iiiii',raw[8:])))
    assert h.replay(lib,initial,cmds,tick)==expected
    lib.df_load.argtypes=[C.c_void_p,C.c_uint32];lib.df_load.restype=C.c_void_p
    buf=C.create_string_buffer(expected);w=lib.df_load(buf,len(expected));assert w
    try:
        assert lib.df_audit_logistics(w)==0
        size=C.c_uint32();assert lib.df_save_size(w,C.byref(size))==0
        out=C.create_string_buffer(size.value);assert lib.df_save(w,out,size.value)==0 and out.raw==expected
    finally:lib.df_destroy(w)
    return p.relative_to(root).as_posix()
if __name__=='__main__':
    paths=sorted(root.rglob('*.initial'))
    if len(sys.argv)>2: paths=[p for p in paths if any(x in p.relative_to(root).as_posix() for x in sys.argv[2:])]
    with concurrent.futures.ProcessPoolExecutor(max_workers=4) as pool:
        futures={pool.submit(one,p):p for p in paths};done=0
        for task in concurrent.futures.as_completed(futures):
            try: print('PASS '+task.result(),flush=True);done+=1
            except Exception as e: print('FAIL '+str(futures[task])+' '+repr(e),flush=True)
        print(f'REPLAY_PASS {done}/{len(paths)}',flush=True)
    sys.exit(0 if done==len(paths) else 1)
