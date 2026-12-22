"""RBX-002: durable HTTP lifecycle, coherent snapshots and crash-window differential."""
import argparse
import ctypes as C
import http.client
import json
import os
from pathlib import Path
import socket
import subprocess
import tempfile
import time
from qualify import Config, Tile, Command, check

TOKEN="rbx002-local-qualification-token"
OWNER="a"*64
OTHER="b"*64
ID="1"*32
ID2="2"*32
ID3="3"*32
UNKNOWN=2**32-1
CONFIG=[19,17,19,4,42,0]

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("--gateway",required=True,type=Path)
    parser.add_argument("--library",required=True,type=Path)
    parser.add_argument("--crash-faults",action="store_true",help="gateway compiled with FORTRESS_RBX002_TEST_FAULTS")
    args=parser.parse_args()
    lib=C.CDLL(str(args.library.resolve()))
    u=C.c_uint32;i=C.c_int32;ptr=C.c_void_p;bp=C.POINTER(C.c_uint8)
    def bind(name,ret,*types):
        f=getattr(lib,name);f.restype=ret;f.argtypes=types;return f
    create=bind("df_create_profile",ptr,C.POINTER(Config),u)
    destroy=bind("df_destroy",None,ptr)
    load=bind("df_load",ptr,bp,u)
    savelen=bind("df_save_size",i,ptr,C.POINTER(u))
    save=bind("df_save",i,ptr,bp,u)
    step=bind("df_step",i,ptr,u)
    begin=bind("df_journal_begin",i,ptr)
    count=bind("df_journal_count",i,ptr)
    copy=bind("df_journal_copy",i,ptr,C.POINTER(Command),i)
    replay=bind("df_replay",ptr,bp,u,C.POINTER(Command),i,u)
    chunk=bind("df_copy_chunk",i,ptr,i,i,i,C.POINTER(Tile),i)
    ops={k:bind(n,i,ptr,i,i,i) for k,n in [(1,"df_designate_mine"),(2,"df_set_stairs"),(5,"df_remove_stairs"),(6,"df_place_wall")]}
    production=bind("df_queue_production",i,ptr,i,i)
    owned=[]
    def native(config):
        w=create(C.byref(Config(*config[:5])),config[5]);check(w,"create native");owned.append(w);return w
    def checkpoint(w):
        n=u();check(savelen(w,C.byref(n))==0 and n.value,"native length")
        data=(C.c_uint8*n.value)();check(save(w,data,n)==0,"native save");return bytes(data)
    def native_load(b):
        a=(C.c_uint8*len(b)).from_buffer_copy(b);w=load(a,len(b));check(w,"native load");owned.append(w);return w
    def records(w):
        n=count(w);check(n>=0,"native record count")
        a=(Command*n)();check(copy(w,a,n)==n,"native journal");return [[r.tick,r.kind,r.a,r.b,r.c] for r in a]
    def native_replay(base,journal,tick):
        b=(C.c_uint8*len(base)).from_buffer_copy(base)
        a=(Command*len(journal))(*(Command(*r) for r in journal))
        w=replay(b,len(base),a,len(a),tick);check(w,"native replay");owned.append(w);return checkpoint(w)
    def native_tiles(w,idx):
        t=(Tile*4096)();check(chunk(w,idx%2,idx//2%2,idx//4,t,4096)==4096,"native chunk")
        return [[getattr(c,n) for n,_ in Tile._fields_] for c in t]
    proc=None;port=None;requests=0;starts=0
    def launch(store,fault=None):
        nonlocal starts
        with socket.socket() as s:
            s.bind(("127.0.0.1",0));p=s.getsockname()[1]
        env={**os.environ,"FORTRESS_GATEWAY_TOKEN":TOKEN}
        env.pop("FORTRESS_RBX002_TEST_CRASH",None)
        if fault:env["FORTRESS_RBX002_TEST_CRASH"]=fault
        starts+=1
        return subprocess.Popen([str(args.gateway.resolve()),str(p),"--store",str(store)],env=env,
                                stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True),p
    def start(store,fault=None):
        nonlocal proc,port
        check(proc is None,"overlapping server")
        proc,port=launch(store,fault)
        for _ in range(200):
            if proc.poll() is not None:
                raise RuntimeError("gateway start failed: "+proc.communicate()[0])
            try:
                with socket.create_connection(("127.0.0.1",port),timeout=.1):pass
                return
            except OSError:time.sleep(.05)
        raise RuntimeError("gateway not ready")
    def stop(expected=None):
        nonlocal proc
        if proc is None:return
        if expected is None and proc.poll() is None:proc.terminate()
        try:output=proc.communicate(timeout=15)[0]
        except subprocess.TimeoutExpired:
            proc.kill();output=proc.communicate()[0]
            raise AssertionError("gateway failed to terminate")
        rc=proc.returncode;proc=None
        if expected is not None:check(rc==expected,(rc,expected,output))
    def request(method,path,payload=None,expected=200,owner=OWNER,decode=True,binary=False):
        nonlocal requests
        requests+=1
        c=http.client.HTTPConnection("127.0.0.1",port,timeout=30)
        headers={"Authorization":"Bearer "+TOKEN,"Content-Type":"application/octet-stream" if binary else "application/json"}
        if owner is not None:headers["X-Fortress-Owner"]=owner
        try:
            if payload is not None and not isinstance(payload,(str,bytes)):
                payload=json.dumps(payload,separators=(",",":"))
            c.request(method,path,body=payload,headers=headers);r=c.getresponse();b=r.read()
            check(r.status==expected,(method,path,r.status,expected,b[:150]))
            return json.loads(b) if decode else b
        finally:c.close()
    path="/v2/worlds/"+ID
    path2="/v2/worlds/"+ID2
    path3="/v2/worlds/"+ID3
    def state():return request("GET",path+"/state")
    def saved():return request("GET",path+"/checkpoint",decode=False)
    def snapshot(pairs):return request("POST",path+"/snapshot",pairs)
    def crash_request(payload):
        # Both crash points terminate the process before an HTTP response.
        try:request("POST",path+"/step",payload)
        except (http.client.RemoteDisconnected,ConnectionResetError,BrokenPipeError):pass
        else:raise AssertionError("crash point returned an acknowledgement")
        stop(73)
    try:
        with tempfile.TemporaryDirectory(prefix="rbx002-") as root:
            store=Path(root)/"worlds";store.mkdir(mode=0o700)
            start(store)
            check(request("GET","/v2/health")=={"protocol":2,"persistent":True},"v2 health")
            request("POST",path,CONFIG,expected=401,owner=None)
            request("POST",path,CONFIG,expected=401,owner="bad")
            new=request("POST",path,CONFIG,expected=201)
            check(new=={"id":ID,"sequence":0,"protocol":2},"stable creation receipt")
            check(request("POST",path,CONFIG,expected=201)==new,"duplicate create")
            request("POST",path,[19,17,19,4,43,0],expected=409)
            request("GET",path+"/state",expected=404,owner=OTHER)
            request("POST",path,CONFIG,expected=404,owner=OTHER)
            second,_=launch(store)
            try:out=second.communicate(timeout=10)[0];check(second.returncode!=0 and "locked" in out,("store lock",out))
            finally:
                if second.poll() is None:second.kill();second.communicate()
            w=native(CONFIG);base=checkpoint(w);check(begin(w)==0,"native journal begin")
            check(saved()==base and request("GET",path+"/baseline",decode=False)==base,"canonical initial state")
            first=snapshot([[j,UNKNOWN] for j in range(8)])
            check(first["sequence"]==0 and first["versions"]==[0]*8 and len(first["entities"])==4,"snapshot metadata")
            for j,c in enumerate(first["chunks"]):
                check(c["index"]==j and c["changed"] and c["tiles"]==native_tiles(w,j),"initial coherent tiles")
            cache=first["versions"];seq=0;receipts=[]
            def batch(commands):
                nonlocal seq
                results=[production(w,a,b) if k==3 else ops[k](w,a,b,c) for k,a,b,c in commands]
                payload=[seq,commands];r=request("POST",path+"/commands",payload)
                seq+=1;check(r["sequence"]==seq and r["results"]==results,"native batch differential")
                receipts.append(("commands",payload,r))
            def advance(n):
                nonlocal seq
                check(step(w,n)==0,"native advance")
                payload=[seq,n];r=request("POST",path+"/step",payload)
                seq+=1;check(r["sequence"]==seq and r["native_status"]==0,"native step differential")
                receipts.append(("step",payload,r))
            # Invalid whole batch cannot change durable state or consume a sequence.
            request("POST",path+"/commands",[0,[[1,18,0,9],[2,99,0,0]]],expected=400)
            check(saved()==base and state()["sequence"]==0,"parse failure atomicity")
            batch([[1,18,0,9],[1,0,0,9],[3,2,2,0]])
            for _ in range(5):advance(32)
            batch([[2,0,0,9],[5,0,0,9],[6,0,0,9],[3,0,1,0]])
            for _ in range(5):advance(32)
            fresh=snapshot([[j,cache[j]] for j in range(8)])
            check(fresh["sequence"]==seq and fresh["tick"]==320 and len(fresh["chunks"])==8,"coherent current frame")
            changed=0
            for j,c in enumerate(fresh["chunks"]):
                check(c["version"]==fresh["versions"][j],"coherent chunk version")
                same=native_tiles(w,j)==first["chunks"][j]["tiles"]
                if c["changed"]:
                    changed+=1;check(c["tiles"]==native_tiles(w,j),"changed tile bytes")
                else:check(same and "tiles" not in c,"omitted changed chunk")
            check(changed>0,"real changed chunks")
            check(all(not c["changed"] for c in snapshot([[j,fresh["versions"][j]] for j in range(8)])["chunks"]),"current cache refresh")
            request("POST",path+"/snapshot",[[0,0],[0,0]],expected=400)
            request("POST",path+"/snapshot",[[0,seq+1]],expected=400)
            request("POST",path+"/snapshot",[[8,0]],expected=400)
            # All committed receipts are stable; different bodies/kinds cannot
            # alias the same expected sequence.
            for route,payload,receipt in receipts:
                check(request("POST",path+"/"+route,payload)==receipt,"duplicate mutation reply")
            request("POST",path+"/step",[0,1],expected=409)
            request("POST",path+"/commands",[0,[[3,2,1,0]]],expected=409)
            request("POST",path+"/commands",[seq+1,[[3,2,1,0]]],expected=409)
            check(seq==state()["sequence"] and saved()==checkpoint(w),"direct canonical checkpoint parity")
            # Occupied temp path forces a real disk admission failure before
            # publication. No sequence, checkpoint, or receipt may be consumed.
            temp=store/(ID+".tmp");temp.write_bytes(b"collision")
            old=saved();request("POST",path+"/step",[seq,1],expected=500)
            check(saved()==old and state()["sequence"]==seq,"pre-publication storage failure rollback")
            temp.unlink()
            j=request("GET",path+"/journal")
            check(j["commands"]==records(w) and native_replay(base,j["commands"],320)==saved(),"persistent replay parity")
            # Restart without any in-memory session, validate versions and receipts.
            stop();start(store)
            check(state()["versions"]==fresh["versions"] and saved()==checkpoint(w),"restart checkpoint/version continuity")
            check(request("POST",path,CONFIG,expected=201)==new,"create retry after restart")
            check(request("POST",path+"/commands",receipts[0][1])==receipts[0][2],"old receipt after restart")
            check(all(not c["changed"] for c in snapshot([[j,fresh["versions"][j]] for j in range(8)])["chunks"]),"cached chunk parity after restart")
            if args.crash_faults:
                previous=saved();previous_seq=seq
                stop();start(store,"before_replace");crash_request([seq,3])
                start(store)
                check(saved()==previous and state()["sequence"]==previous_seq,"before-replace crash rollback")
                check(not (store/(ID+".tmp")).exists(),"orphan temp recovery")
                advance(3)
                stop();start(store,"after_replace");crash_request([seq,4])
                check(step(w,4)==0,"native after-replace reference");seq+=1
                start(store)
                check(saved()==checkpoint(w) and state()["sequence"]==seq,"post-replace recovery")
                prior=saved();r=request("POST",path+"/step",[seq-1,4])
                check(r["sequence"]==seq and r["tick"]==327 and saved()==prior,"lost acknowledgement exact retry")
                request("POST",path+"/step",[seq-1,5],expected=409)
                check(native_replay(base,request("GET",path+"/journal")["commands"],327)==prior,"crash recovery replay")
                print("PASS actual abrupt process exits before and after durable replacement; lost acknowledgement retried exactly")
            # Import via binary canonical checkpoint; new world has independent
            # identity, versions, receipt sequence and journal baseline.
            imported=saved();r=request("POST",path2+"/import",imported,201,owner=OTHER,binary=True)
            check(r["id"]==ID2 and r["sequence"]==0,"import receipt")
            check(request("POST",path2+"/import",imported,201,owner=OTHER,binary=True)==r,"import duplicate")
            request("GET",path2+"/state",owner=OWNER,expected=404)
            request("POST",path2+"/import",base,owner=OTHER,expected=409,binary=True)
            request("POST",path3+"/import",b"garbage",expected=400,binary=True)
            big=native([64,64,64,0,42,0])
            request("POST",path3+"/import",checkpoint(big),expected=400,binary=True)
            check(request("GET",path2+"/baseline",owner=OTHER,decode=False)==imported,"import baseline exact")
            imp=native_load(imported);check(begin(imp)==0 and step(imp,7)==0,"import native resume")
            reply=request("POST",path2+"/step",[0,7],owner=OTHER)
            check(reply["sequence"]==1 and request("GET",path2+"/checkpoint",decode=False,owner=OTHER)==checkpoint(imp),"import resumed parity")
            check(saved()==imported,"session isolation")
            stop();start(store)
            check(request("GET",path2+"/checkpoint",decode=False,owner=OTHER)==checkpoint(imp),"import restart continuity")
            check(request("POST",path2+"/import",imported,201,owner=OTHER,binary=True)==r,"import receipt after restart")
            # Fill all persistent world slots, no accidental eviction or deletion.
            request("POST",path3,[4,4,3,0,1,0],expected=201)
            # Exhaust every receipt slot without evicting the oldest key.
            oldest=None
            for q in range(512):
                rcap=request("POST",path3+"/step",[q,1])
                check(rcap["sequence"]==q+1,"receipt capacity sequence")
                if q==0:oldest=rcap
            request("POST",path3+"/step",[512,1],expected=429)
            check(request("POST",path3+"/step",[0,1])==oldest,"old receipt retained at capacity")
            check(request("GET",path3+"/state")["tick"]==512,"exhaustion cannot advance world")
            request("POST","/v2/worlds/"+"4"*32,[4,4,3,0,2,0],expected=201)
            request("POST","/v2/worlds/"+"5"*32,[4,4,3,0,3,0],expected=429)
            stop();start(store)
            check(request("POST",path3+"/step",[0,1])==oldest,"oldest receipt retained through capacity restart")
            request("POST",path3+"/step",[512,1],expected=429)
            request("POST","/v2/worlds/"+"5"*32,[4,4,3,0,3,0],expected=429)
            stop()
            # A checksum-damaged file fails closed at startup rather than losing
            # the world's last committed state or silently recreating it.
            corrupt=Path(root)/"corrupt";corrupt.mkdir(mode=0o700)
            record=bytearray((store/(ID+".rbx2")).read_bytes());record[len(record)//2]^=1
            (corrupt/(ID+".rbx2")).write_bytes(record)
            badproc,_=launch(corrupt)
            try:out=badproc.communicate(timeout=15)[0];check(badproc.returncode!=0 and "checksum" in out,("corruption detection",out))
            finally:
                if badproc.poll() is None:badproc.kill();badproc.communicate()
            print(f"PASS persistent direct/replay, coherent chunk versions, import, ownership, lock, retention and corruption gates; {requests} HTTP requests, {starts} process launches")
            print(f"PASS world={ID} sequence={seq} canonical bytes={len(imported)} exact receipts={len(receipts)}")
    finally:
        stop()
        for w in owned:destroy(w)

if __name__=="__main__":main()
