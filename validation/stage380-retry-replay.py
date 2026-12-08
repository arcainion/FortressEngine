"""Retry retained fixture paths not yet passed by the full native consumer."""
import ctypes as C, pathlib, importlib.util, sys, struct, concurrent.futures
root=pathlib.Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location('helpers',root/'fe317-compare-replay.py'); h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
libpath=sys.argv[1]; log=root/'stage380/native-consumer.log'
def one(p):
    lib=h.engine(libpath); assert lib.df_feature_version()==164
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
    paths=sorted(root.rglob('*.initial'));names={p.relative_to(root).as_posix() for p in paths};assert len(names)==276
    done={line[5:].strip() for line in log.read_text().splitlines() if line.startswith('PASS ')}
    retry=root/'stage380/retry-replay.log'
    if retry.exists():done.update(line[5:].strip() for line in retry.read_text().splitlines() if line.startswith('PASS '))
    assert done<=names
    pending=[p for p in paths if p.relative_to(root).as_posix() not in done]
    print(f'Completed before retry={len(done)} pending={len(pending)}',flush=True)
    with retry.open('a') as f, concurrent.futures.ProcessPoolExecutor(max_workers=4) as pool:
        futures={pool.submit(one,p):p for p in pending}
        for task in concurrent.futures.as_completed(futures):
            try:name=task.result();done.add(name);print('PASS '+name,file=f,flush=True)
            except Exception as e:print('FAIL '+str(futures[task])+' '+repr(e),file=f,flush=True)
        print(f'COMBINED_REPLAY_PASS {len(done)}/{len(names)}',file=f,flush=True)
    sys.exit(0 if done==names else 1)
