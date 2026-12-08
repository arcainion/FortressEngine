"""Replay every retained fixture triple through a native library. Records each outcome, including duplicate copies. Usage: python script lib [timeout]."""
import ctypes as C, importlib.util, pathlib, struct, sys, time, subprocess, hashlib, json
root=pathlib.Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location('helpers',root/'fe317-compare-replay.py'); h=importlib.util.module_from_spec(spec); spec.loader.exec_module(h)
if len(sys.argv)>3 and sys.argv[3]=='--one':
 p=pathlib.Path(sys.argv[4]); lib=h.engine(sys.argv[1]); assert lib.df_feature_version()==157
 initial=p.read_bytes(); expected=p.with_suffix('.expected').read_bytes(); raw=p.with_suffix('.journal').read_bytes(); tick,n=struct.unpack_from('<II',raw); assert len(raw)==8+n*20
 cmds=(h.Command*n)(*(h.Command(*row) for row in struct.iter_unpack('<Iiiii',raw[8:])))
 result=h.replay(lib,initial,cmds,tick); assert result==expected, f'byte mismatch: {len(result)} vs {len(expected)}; SHA256 {hashlib.sha256(result).hexdigest()} vs {hashlib.sha256(expected).hexdigest()}'
 # Also load the retained final snapshot independently and require canonical byte equality and ownership audit.
 lib.df_load.argtypes=[C.c_void_p,C.c_uint32]; lib.df_load.restype=C.c_void_p
 buf=C.create_string_buffer(expected); w=lib.df_load(buf,len(expected)); assert w,'final snapshot rejected'
 try:
  assert lib.df_audit_logistics(w)==0
  size=C.c_uint32(); assert lib.df_save_size(w,C.byref(size))==0
  out=C.create_string_buffer(size.value); assert lib.df_save(w,out,size.value)==0 and out.raw==expected
 finally: lib.df_destroy(w)
 print(f'{n} commands {tick} ticks {len(expected)} bytes; replay + load + audit PASS'); sys.exit(0)
limit=float(sys.argv[2]) if len(sys.argv)>2 else 180
paths=sorted(root.rglob('*.initial'),key=lambda p:(p.parent.name,p.name)); print(f'Inventory: {len(paths)} retained triples; per-case timeout {limit}s',flush=True)
counts={}; hashes=set(); report=root/'stage371-replay-results.jsonl'
with report.open('w') as f:
 for p in paths:
  start=time.monotonic(); detail=''; status='FAIL'
  try:
   key=hashlib.sha256(p.read_bytes()+p.with_suffix('.journal').read_bytes()+p.with_suffix('.expected').read_bytes()).hexdigest(); hashes.add(key)
   r=subprocess.run([sys.executable,__file__,sys.argv[1],str(limit),'--one',str(p)],capture_output=True,text=True,timeout=limit); detail=(r.stdout+r.stderr).strip(); status='PASS' if r.returncode==0 else 'FAIL'
  except subprocess.TimeoutExpired:status='TIMEOUT';detail='per-case execution deadline'
  except Exception as e:status='ERROR';detail=repr(e)
  row=dict(fixture=str(p.relative_to(root)),status=status,seconds=round(time.monotonic()-start,3),detail=detail); counts[status]=counts.get(status,0)+1; f.write(json.dumps(row)+'\n');f.flush(); print(row['fixture'],status,row['seconds'],detail,flush=True)
print('SUMMARY',counts,'distinct content hashes',len(hashes),flush=True); sys.exit(0 if counts.get('PASS')==len(paths) else 1)
