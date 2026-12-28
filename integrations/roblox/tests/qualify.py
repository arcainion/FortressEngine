"""RBX-001 real HTTP / independent linked C ABI differential (standard library only)."""
import argparse
import ctypes as C
import http.client
import json
import os
import socket
import subprocess
import time
from pathlib import Path

TOKEN = "rbx001-local-qualification-token"
H = {"Authorization": "Bearer " + TOKEN, "Content-Type": "application/json"}
class Config(C.Structure):
    _fields_ = [(n, C.c_int32) for n in ("width", "height", "levels", "dwarves")] + [("seed", C.c_uint32)]
class Tile(C.Structure):
    _fields_ = [(n, C.c_int32) for n in ("material", "hardness", "water", "temperature", "ore", "designation", "stairs")]
class Command(C.Structure):
    _fields_ = [("tick", C.c_uint32)] + [(n,C.c_int32) for n in ("kind","a","b","c")]

def check(condition, detail):
    if not condition:
        raise AssertionError(detail)

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--gateway", required=True, type=Path)
    parser.add_argument("--library", required=True, type=Path)
    args = parser.parse_args()
    lib = C.CDLL(str(args.library.resolve()))
    def bind(name, ret, *types):
        f = getattr(lib, name); f.restype = ret; f.argtypes = types; return f
    ptr=C.c_void_p; u=C.c_uint32; i=C.c_int32; bytesp=C.POINTER(C.c_uint8)
    create=bind("df_create_profile",ptr,C.POINTER(Config),u)
    destroy=bind("df_destroy",None,ptr)
    savelen=bind("df_save_size",i,ptr,C.POINTER(u))
    save=bind("df_save",i,ptr,bytesp,u)
    journalbegin=bind("df_journal_begin",i,ptr)
    count=bind("df_journal_count",i,ptr)
    copy=bind("df_journal_copy",i,ptr,C.POINTER(Command),i)
    replay=bind("df_replay",ptr,bytesp,u,C.POINTER(Command),i,u)
    step=bind("df_step",i,ptr,u)
    chunk=bind("df_copy_chunk",i,ptr,i,i,i,C.POINTER(Tile),i)
    revisions=bind("df_chunk_revisions",i,ptr,C.POINTER(C.c_uint64),i)
    ops={k:bind(name,i,ptr,i,i,i) for k,name in [(1,"df_designate_mine"),(2,"df_set_stairs"),(5,"df_remove_stairs"),(6,"df_place_wall")]}
    production=bind("df_queue_production",i,ptr,i,i)
    def snapshot(w):
        n=u(); check(savelen(w,C.byref(n))==0 and n.value, "save size")
        data=(C.c_uint8*n.value)(); check(save(w,data,n)==0,"save")
        return bytes(data)
    def journal(w):
        n=count(w); check(n>=0,"journal count")
        cmds=(Command*n)(); check(copy(w,cmds,n)==n,"journal copy")
        return [[c.tick,c.kind,c.a,c.b,c.c] for c in cmds]
    with socket.socket() as s:
        s.bind(("127.0.0.1",0)); port=s.getsockname()[1]
    proc=subprocess.Popen([str(args.gateway.resolve()),str(port)],env={**os.environ,"FORTRESS_GATEWAY_TOKEN":TOKEN},
                          stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
    owned=[]
    requests=0
    def request(method,path,payload=None,expected=200,headers=None,decode=True):
        nonlocal requests
        requests+=1
        c=http.client.HTTPConnection("127.0.0.1",port,timeout=15)
        try:
            if payload is not None and not isinstance(payload,(str,bytes)):
                payload=json.dumps(payload,separators=(",",":"))
            c.request(method,path,body=payload,headers=H if headers is None else headers)
            response=c.getresponse(); body=response.read()
            check(response.status==expected,(method,path,response.status,expected,body[:200]))
            return json.loads(body) if decode else body
        finally:
            c.close()
    def raw_request(data, expected):
        nonlocal requests
        requests+=1
        with socket.create_connection(("127.0.0.1",port),timeout=10) as s:
            s.sendall(data); s.shutdown(socket.SHUT_WR)
            result=b""
            while True:
                block=s.recv(8192)
                if not block: break
                result+=block
            check(result.startswith(f"HTTP/1.1 {expected} ".encode()),result[:200])
    try:
        for _ in range(100):
            if proc.poll() is not None:
                raise RuntimeError("gateway exited before readiness")
            try:
                with socket.create_connection(("127.0.0.1",port),timeout=.1): pass
                break
            except OSError: time.sleep(.05)
        else: raise RuntimeError("gateway not ready")
        health=request("GET","/v1/health")
        check(health=={"protocol":1,"abi":bind("df_abi_version",u)(),"feature":bind("df_feature_version",u)()},"ABI identity")
        request("GET","/v1/health",expected=401,headers={})
        request("GET","/v1/health",expected=400,headers={**H,"Host":"example.com"})
        auth=f"Authorization: Bearer {TOKEN}\r\n".encode()
        head=b"POST /v1/worlds HTTP/1.1\r\nHost: 127.0.0.1\r\n"+auth+b"Content-Type: application/json\r\n"
        raw_request(head+b"Content-Length: 0\r\nContent-Length: 1\r\n\r\n",400)
        # Deliberately separate headers and body to reproduce Windows TCP
        # reset on rejection while the authenticated request body is unread.
        with socket.create_connection(("127.0.0.1",port),timeout=10) as sock:
            sock.sendall(head.replace(b"application/json",b"text/plain")+b"Content-Length: 2\r\n\r\n")
            time.sleep(.05)
            sock.sendall(b"{}")
            response=b""
            while True:
                block=sock.recv(8192)
                if not block: break
                response+=block
            check(response.startswith(b"HTTP/1.1 415 "),response[:200])

        raw_request(head+b"Transfer-Encoding: chunked\r\n\r\n0\r\n\r\n",400)
        raw_request(head+b"Content-Length: 8193\r\n\r\n",413)
        raw_request(head+b"Content-Length: 1\r\n\r\n[]",400)
        for invalid in ([256,256,64,1,42,0],[16,16,8,129,42,0],[4,4,3,0,42,1],
                        [19,17,19,4,42,2], "[19,17,19,4,42.0,0]", "[19,17,19,4,042,0]",
                        "[19,17,19,4,4294967296,0]","[19,17,19,4,42,0] true"):
            request("POST","/v1/worlds",invalid,expected=400)
        request("POST","/v1/worlds",[19,17,19,4,42,0],expected=415,headers={**H,"Content-Type":"text/plain"})
        # Edge chunks (19x17x19), populated legacy world and independent equivalent.
        path="/v1/worlds/"+str(request("POST","/v1/worlds",[19,17,19,4,42,0],201)["id"])
        w=create(C.byref(Config(19,17,19,4,42)),0); check(w,"create native"); owned.append(w)
        initial=snapshot(w); check(journalbegin(w)==0,"native journal begin")
        def state(): return request("GET",path+"/state")
        def checkpoint(): return request("GET",path+"/checkpoint",decode=False)
        check(initial==checkpoint(),"initial checkpoint parity")
        check(state()["tick"]==0 and state()["sequence"]==0,"initial state")
        check(len(state()["entities"])==4,"resident entity count")
        def verify_chunks():
            st=state(); rv=(C.c_uint64*8)()
            check(revisions(w,rv,8)==8,"native revisions")
            check(st["revisions"]==list(map(str,rv)),"manifest parity")
            for z in range(2):
                for y in range(2):
                    for x in range(2):
                        prefix=f"{path}/chunk/{x}/{y}/{z}/"
                        t=(Tile*4096)()
                        check(chunk(w,x,y,z,t,4096)==4096,"native chunk")
                        reply=request("GET",prefix+"none")
                        check(reply["sequence"]==st["sequence"] and reply["changed"],"chunk metadata")
                        check(reply["tiles"]==[[getattr(cell,n) for n,_ in Tile._fields_] for cell in t],"4096 tile parity")
                        same=request("GET",prefix+reply["revision"])
                        check(not same["changed"] and "tiles" not in same,"conditional chunk")
            return st
        start=verify_chunks()
        seq=0
        def batch(commands):
            nonlocal seq
            native=[]
            for k,a,b,c in commands:
                native.append(production(w,a,b) if k==3 else ops[k](w,a,b,c))
            r=request("POST",path+"/commands",[seq,commands]); seq+=1
            check(r["sequence"]==seq and not r["faulted"] and r["results"]==native,"batch native statuses")
        def advance(n):
            nonlocal seq
            check(step(w,n)==0,"direct native advance")
            r=request("POST",path+"/step",[seq,n]); seq+=1
            check(r["sequence"]==seq and r["native_status"]==0 and not r["faulted"],"step receipt")
        # Entire malformed batch is rejected before execution; valid but rejected
        # operations are reported individually without rolling back prior successes.
        request("POST",path+"/commands",[seq,[[1,18,0,9],[42,0,0,0]]],expected=400)
        request("POST",path+"/commands",[seq,[[1,19,0,9]]],expected=400)
        request("POST",path+"/commands",[seq,[]],expected=400)
        request("POST",path+"/commands",[seq,[[3,2,1,0]]*65],expected=400)
        request("POST",path+"/step",[seq,33],expected=400)
        request("GET",path+"/chunk/2/0/0/none",expected=400)
        check(checkpoint()==initial and state()["sequence"]==0,"malformed requests changed state")
        batch([[1,18,0,9],[1,0,0,9],[3,2,2,0]])
        check(request("GET",path+"/journal")["commands"]==journal(w),"mixed accepted/rejected journal parity")
        after=verify_chunks()
        check(start["revisions"]!=after["revisions"],"real terrain delta")
        for j in (0,1):
            request("POST",path+"/commands",[0,[[3,2,1,0]]],expected=409)
            request("POST",path+"/step",[0,1],expected=409)
        check(checkpoint()==snapshot(w),"stale mutation changed canonical state")
        for _ in range(5): advance(32)
        batch([[2,0,0,9],[5,0,0,9],[6,0,0,9],[3,0,1,0]])
        for _ in range(5): advance(32)
        st=verify_chunks()
        final=checkpoint(); check(final==snapshot(w),"final direct checkpoint parity")
        records=request("GET",path+"/journal")
        check(records["commands"]==journal(w) and records["tick"]==320 and records["sequence"]==seq,"journal/tick receipts")
        base=(C.c_uint8*len(initial)).from_buffer_copy(initial)
        arr=(Command*len(records["commands"]))(*(Command(*r) for r in records["commands"]))
        rw=replay(base,len(initial),arr,len(arr),st["tick"]); check(rw,"native replay"); owned.append(rw)
        check(final==snapshot(rw),"replayed checkpoint byte mismatch")
        print(f"PASS native direct/replay exact {len(final)} bytes, tick={st['tick']}, commands={len(arr)}, sequence={seq}")
        # Four independent sessions, geological profile, empty entity arrays, lifecycle and no ID reuse.
        others=[]
        for config in ([16,16,8,0,99,1],[4,4,3,0,1,0],[4,4,3,0,2,0]):
            created=request("POST","/v1/worlds",config,201)
            others.append("/v1/worlds/"+str(created["id"]))
            check(created["state"]["entities"]==[],"empty entity array")
            direct=create(C.byref(Config(*config[:5])),config[5]); check(direct,"native extra session"); owned.append(direct)
            check(request("GET",others[-1]+"/checkpoint",decode=False)==snapshot(direct),"independent session parity")
        request("POST","/v1/worlds",[4,4,3,0,3,0],expected=429)
        check(checkpoint()==final,"other worlds modified first")
        request("DELETE",others[0]); request("GET",others[0]+"/state",expected=404)
        newer=request("POST","/v1/worlds",[4,4,3,0,3,0],201)
        check("/v1/worlds/"+str(newer["id"]) not in others,"session ID reused")
        for target in [path,*others[1:],"/v1/worlds/"+str(newer["id"])]: request("DELETE",target)
        request("GET",path+"/state",expected=404)
        print(f"PASS HTTP lifecycle, authorization, caps, malformed input, chunk delta, isolation ({requests} requests)")
    finally:
        for w in owned: destroy(w)
        proc.terminate()
        try: output=proc.communicate(timeout=10)[0]
        except subprocess.TimeoutExpired:
            proc.kill(); output=proc.communicate()[0]
        print(output,end="")

if __name__=="__main__": main()
