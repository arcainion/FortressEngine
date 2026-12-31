#!/usr/bin/env python3
"""Independent FPA1/FPT1 framing, checkpoint hash and exact ancestry checks.
The expected head must come from an independent trusted source in deployment.
Native replay is performed separately by the C++ contract test.
"""
import argparse
import hashlib
import struct
import zlib
from pathlib import Path

def require(ok, reason):
    if not ok:
        raise ValueError(reason)

def digest(data):
    return hashlib.sha256(data).digest()

def crc(data):
    require(len(data) >= 4 and zlib.crc32(data[:-4]) == struct.unpack_from("<I", data, len(data)-4)[0], "CRC")

def certified_ledger(state, mass_out=None):
    """Independently validate FEI1 v5 framing and complete receipt coverage.
    Native per-UID mass/frontier equality is checked by the C++ replay.
    """
    crc(state)
    _,version,flags,scope,inner,items,receipts=struct.unpack_from("<4sHHQIII",state)
    require(version==5 and not flags and scope and items<=4096 and receipts<=4096,"FEI5 header")
    start=28+inner+22*items
    end=start+71*receipts
    require(end+12<=len(state),"FEI5 receipt extent")
    nf,nc=struct.unpack_from("<II",state,end);end+=8
    require(1<=nf<=8 and nc<=receipts and len(state)==end+16*(nf+nc)+4,"FEI5 certificate extent")
    worlds={}
    prior=0
    for j in range(nf):
        world,total=struct.unpack_from("<QQ",state,end+16*j)
        require(world>prior,"FEI5 frontier order");worlds[world]=total;prior=world
    end+=16*nf
    bindings={};departures={}
    for j in range(receipts):
        row=start+71*j
        source,dest,source_uid,result_uid=struct.unpack_from("<QQII",state,row+16)
        stage=state[row+64];mass=state[row+70]
        require(1<=stage<=3 and mass<=7,"FEI5 receipt fields")
        source_key=(source,source_uid)
        if source_key in bindings: departures[source_key]=mass
        if mass and stage!=1:
            owner=dest if stage==2 else source
            if owner in worlds: bindings[(owner,result_uid)]=mass
    seen=set();prior=(0,0)
    for j in range(nc):
        world,uid,mass=struct.unpack_from("<QII",state,end+16*j);key=(world,uid)
        require(key>prior and key in bindings and mass<=7 and (key not in departures or mass==departures[key]),"FEI5 binding");seen.add(key);prior=key
        if mass_out is not None: mass_out[key]=mass
    require(seen==set(bindings),"FEI5 missing imported binding")
    return worlds

def native_hub_state(archive, world):
    """Independent reader of native structural stockpile envelope 43.
    Validate nested extent and native FNV-1a checksum, not merely a byte match.
    FEI1/FEA1 offsets are versioned and the caller supplies the known world."""
    state=checkpoint(archive)[-1]
    inner=struct.unpack_from("<I",state,16)[0];adapter=state[28:28+inner]
    crc(adapter);require(adapter[:4]==b"FEA1","adapter format")
    ns,nc,nw=struct.unpack_from("<III",adapter,16);p=28+ns+nc
    image=None
    for _ in range(nw):
        wid,_,actors,size=struct.unpack_from("<QQII",adapter,p);p+=24+12*actors
        require(p+size<=len(adapter)-4,"native world extent")
        if wid==world: image=adapter[p:p+size]
        p+=size
    require(image is not None and p==len(adapter)-4,"native world coverage")
    # Locate the base DFSF image by its versioned config and native checksum.
    # Wrappers can have arbitrary prefix sizes; do not assume a fixed offset.
    start=0;configs=[]
    while True:
        at=image.find(b"DFSF",start)
        if at<0: break
        start=at+4
        if at+28>len(image): continue
        version,w,h,d,workers,_=struct.unpack_from("<6I",image,at+4)
        if not (1<=version<=11 and 4<=w<=256 and 4<=h<=256 and 3<=d<=64 and workers<=1000): continue
        minimum=at+80+28*w*h*d+88*workers
        if minimum+4>len(image): continue
        hashval=2166136261
        for i in range(at,len(image)-4):
            hashval=((hashval^image[i])*16777619)&0xffffffff
            end=i+1
            if end>=minimum and (end-at)%4==0 and hashval==struct.unpack_from("<I",image,end)[0]:
                configs.append((w,h,d));break
    require(len(configs)==1,"native base configuration/checksum")
    dims=configs[0]
    marker=struct.pack("<II",0x46534644,43);start=0;found=[]
    while True:
        at=image.find(marker,start)
        if at<0: break
        start=at+8
        if at+16>len(image): continue
        nested,n=struct.unpack_from("<II",image,at+8);head=at+16+4*n;end=head+nested
        if n==0 or n>65536 or nested<84 or end+4>len(image) or image[head:head+4]!=b"DFSF": continue
        h=2166136261
        for byte in image[at:end]: h=((h^byte)*16777619)&0xffffffff
        if h!=struct.unpack_from("<I",image,end)[0]: continue
        cells=struct.unpack_from(f"<{n}I",image,at+16)
        require(list(cells)==sorted(set(cells)) and all(c<dims[0]*dims[1]*dims[2] for c in cells),"native hub membership ordering/bounds");found.append(set(cells))
    require(len(found)<=1,"ambiguous stockpile envelope")
    return dims,found[0] if found else set()

def native_hubs(archive,world):
    return native_hub_state(archive,world)[1]

def hub_edits(before,after,edits,worlds=()):
    """Replay explicit and native command-boundary membership changes.
    Legacy native ticks may change hubs without receipts, so arbitrary mixed
    segments containing those commands require a separately scoped check."""
    by_world={}
    for world in set(worlds)|{e[0] for e in edits}:
        dims,old=native_hub_state(before,world)
        other,new=native_hub_state(after,world)
        require(dims==other,"native hub configuration")
        by_world[world]=(dims,old,new)
    for world,action,at in edits:
        (w,h,d),old,new=by_world[world]
        if isinstance(at,int):
            site=at
        else:
            x,y,z=at
            require(0<=x<w and 0<=y<h and 0<=z<d,"native hub position/configuration")
            site=x+w*(y+h*z)
        require(action in (1,2) and 0<=site<w*h*d,"native hub position/configuration")
        require((site not in old) if action==1 else (site in old),"native hub edit predecessor")
        if action==1: old.add(site)
        else: old.remove(site)
    for _,old,new in by_world.values():
        require(old==new,"native hub endpoint delta")

def hub_delta(before,after,world,action,at):
    hub_edits(before,after,[(world,action,at)])

def checkpoint(data):
    crc(data)
    require(len(data) >= 108, "short FPA1")
    magic, version, generation, commands, events, parent, proof, size, rows = struct.unpack_from("<4sIQQQ32s32sII", data)
    require(magic == b"FPA1" and version == 1 and generation and rows <= 65536 and len(data) == 108+size+81*rows, "FPA1 framing")
    state = data[104:104+size]
    require(state[:4] == b"FEI1", "native ledger")
    if state[4:6]==b"\x05\x00": certified_ledger(state)
    epoch_rows(data)
    return generation,commands,events,parent,proof,state

def valid_nutrition(r):
    a,b=r[8:10]
    def tup(state,worker,dest):
        return worker==r[3] and dest in (-1,r[4]) if state==9 else state in (0,3,4) and worker==0 and dest==-1
    return (r[2]==13 and r[3]>0 and r[4]>=0 and r[5]>0 and 9<=r[6]<=11 and r[6]==r[7]
        and tup(a,r[10],r[12]) and tup(b,r[11],r[13])
        and ((a in (0,3) and b in (9,4)) or (a==9 and b in (0,3,4)))
        and (b!=9 or r[13]==(r[4] if a==3 else -1))
        and (0<=r[14]<=125000 if b==4 else r[14]==0))

def valid_rescue(r):
    a,b=r[8:10]
    def tup(state,worker,dest,progress):
        return worker>0 and worker!=r[5] and dest==r[4] and progress>=0 if state==1 else state==0 and worker==0 and dest==-1 and progress==0
    return (r[2]==14 and r[3]==0 and r[4]>=0 and r[5]>0 and tup(a,r[10],r[12],r[6]) and tup(b,r[11],r[13],r[7])
        and (a or b) and (not a or not b or r[10]==r[11]) and (not b or (r[7] in (0,r[6],r[6]+1) if a else r[7]<=1))
        and (r[14]==0 if b else r[14] in (0,1)))

def valid_access(r):
    a,b=r[8:10]
    def tup(state,worker,dest,progress):
        return worker>0 and worker!=r[5] and dest>=0 and 0<=progress<10 if state==1 else state==0 and worker==0 and dest==-1 and progress==0
    if not (r[2]==15 and 1<=r[3]<=3 and r[5]>0 and r[4]>=0 and tup(a,r[10],r[12],r[6]) and tup(b,r[11],r[13],r[7]) and (a or b) and r[4]==(r[12] if a else r[13])): return False
    if not b: return r[14] in (0,1)
    if r[14]: return False
    if not a: return r[7]==0
    return r[10]==r[11] and (r[7] in (r[6],r[6]+1) if r[12]==r[13] else r[3]!=1 and r[7]==0)

def access_key(victim): return -(1<<31)+victim

def path_key(victim,ordinal): return -(1<<30)+victim*8+ordinal

def valid_path(r):
    j=r[14]
    def endpoint(length,state,worker,tile):
        return 0<=length<={1:1,2:3,3:8}.get(r[3],0) and state==int(j<length) and (worker>0 and worker!=r[5] and tile>=0 if state else worker==0 and tile==-1)
    return r[2]==16 and 1<=r[3]<=3 and 0<r[5]<(1<<26) and 0<=j<8 and endpoint(r[6],r[8],r[10],r[12]) and endpoint(r[7],r[9],r[11],r[13]) and (r[8] or r[9]) and r[4]==(r[12] if r[8] else r[13])

def path_groups(rows,environment,strict=False):
    groups={};started=False
    for r in rows:
        if r[2]!=16:
            require(not started,"path rows must be a suffix");continue
        started=True;require(valid_path(r),"path cell grammar");groups.setdefault(r[5],[]).append(r)
    for victim,group in groups.items():
        n,m=group[0][6:8];require(len(group)==max(n,m) and [r[14] for r in group]==list(range(max(n,m))),"path ordinal coverage")
        require(all(r[3]==group[0][3] and r[6:8]==(n,m) for r in group),"path length/kind")
        for pos,length,workerpos in ((12,n,10),(13,m,11)):
            cells=[r[pos] for r in group[:length]];workers={r[workerpos] for r in group[:length]};require(len(set(cells))==length and len(workers)<=1,"path uniqueness/worker")
        if environment and m:require(n==m and all(r[12]==r[13] and r[10]==r[11] for r in group),"environment path mutation")

    # Already known paths can only lose the leading cell per chronological
    # access advance; cancellation ends the known route lifetime.
    known={v:(g[0][3],g[0][10],[r[12] for r in g[:g[0][6]]]) for v,g in groups.items() if g[0][6]}
    i=0
    while i<len(rows):
        r=rows[i];i+=1
        require(r[2]!=17,"orphan admission path cell")
        if r[2]!=15: continue
        if strict and not r[8]:
            require(r[5] not in known and r[9] and i<len(rows),"path admission boundary")
            n=rows[i][7];require(1<=n<=8 and i+n<=len(rows),"admission path extent")
            cells=[]
            for j in range(n):
                e=rows[i];i+=1
                require(e[2]==17 and valid_path(e[:2]+(16,)+e[3:]) and e[6]==0 and e[7]==n and e[5]==r[5] and e[3]==r[3] and e[11]==r[11] and e[14]==j,"admission path cell")
                cells.append(e[13])
            require(cells[0]==r[13] and len(set(cells))==n,"admission face/uniqueness")
            known[r[5]]=(r[3],r[11],cells);continue
        if r[5] not in known:
            require(not strict,"unknown access lifetime")
            continue
        kind,worker,cells=known[r[5]]
        require(r[8] and (r[3],r[10],r[12])==(kind,worker,cells[0]),"path face chronology")
        if not r[9]:
            del known[r[5]]
        elif r[13]!=r[12]:
            cells.pop(0)
            require(cells and cells[0]==r[13],"path chronological suffix")
    for v,(kind,worker,cells) in known.items():
        require(v in groups,"missing terminal path")
        g=groups[v];require(g[0][7]==len(cells) and all(r[3]==kind and r[11]==worker and r[13]==cell for r,cell in zip(g,cells)),"path terminal suffix")
    if strict: require(set(known)=={v for v,g in groups.items() if g[0][7]},"terminal path coverage")

def lifetime_verifier_regression():
    for kind in (1,2,3):
        before=list(range(100,100+kind));after=list(range(104,104+kind));rows=[]
        def row(k,site,bt,at,bs,ast,bw,aw,bd,ad,j):
            return (12,len(rows),k,kind,site,1,bt,at,bs,ast,bw,aw,bd,ad,j)
        rows.append(row(15,before[0],2,0,1,0,2,0,before[0],-1,0))
        rows.append(row(15,after[0],0,0,0,1,0,3,-1,after[0],0))
        for j,tile in enumerate(after): rows.append(row(17,tile,0,len(after),0,1,0,3,-1,tile,j))
        for j,tile in enumerate(before): rows.append(row(16,tile,len(before),len(after),1,1,2,3,tile,after[j],j))
        path_groups(rows,False,True)
        forged=[rows[1:],[rows[1],rows[0]]+rows[2:],rows[:2]+rows[3:]]
        for variant in forged:
            try: path_groups(variant,False,True)
            except ValueError: pass
            else: raise AssertionError("accepted forged same-tick lifetime")
    print("FE-035 independent same-tick verifier modes=3, three mutations each PASS")

HUB_BASE=-(1<<28)
HUB_LIMIT=256*256*64
LIFETIME=-(1<<29)+4
ENV_ORDER=-(1<<29)+5
ENV_CAUSAL=-(1<<29)+6

def hub_epoch_key(k):return HUB_BASE<=k<HUB_BASE+HUB_LIMIT

def valid_hub_event(r):
    return (r[2] in (18,20,21) and 0<=r[4]<HUB_LIMIT and r[5]==r[4]+1 and r[6:8]==(0,0)
            and r[10:15]==(0,0,-1,-1,0) and (r[8:10]==(1,1) if r[2:4]==(21,1) else r[8:10] in ((0,1),(1,0)))
            and (1<=r[3]<=9 if r[2]==20 else r[3] in (1,2) if r[2]==21 else r[3]==0))

def lifetime_endpoint(archive,epochs):
    for world,key in epochs:
        if key==LIFETIME:
            dims,sites=native_hub_state(archive,world)
            bound=dims[0]*dims[1]*dims[2]
            rows={k-HUB_BASE:v for (w,k),v in epochs.items() if w==world and hub_epoch_key(k)}
            require((world,-(1<<29)+2) in epochs and all(0<=site<bound for site in rows),"hub lifetime authority/bounds")
            observed={site for site,v in rows.items() if v[2][9]}
            require(observed==sites,"hub lifetime endpoint")
        if key==ENV_CAUSAL:require((world,ENV_ORDER) in epochs,"causal environment authority")
        if key==ENV_ORDER:require((world,LIFETIME) in epochs,"environment order authority")
        if hub_epoch_key(key):require((world,LIFETIME) in epochs,"orphan hub lifetime")

def epoch_rows(data):
    size,rows=struct.unpack_from("<II",data,96)
    previous = (0,0)
    result={}
    for i in range(rows):
        world, uid, epoch, observed = struct.unpack_from("<QiQB", data,104+size+i*81)
        require((world,uid)>previous and world and uid and epoch and observed in (0,1), "epoch row")
        event=struct.unpack_from("<2I13i",data,104+size+i*81+21)
        if uid in (-(1<<31),-(1<<29),-(1<<29)+1,-(1<<29)+2,-(1<<29)+3,LIFETIME,ENV_ORDER,ENV_CAUSAL):
            require(epoch==1 and not observed and not any(event),"geometry authority marker")
            previous=(world,uid);result[previous]=(epoch,observed,event);continue
        if hub_epoch_key(uid):
            require(observed and valid_hub_event(event) and event[4]==uid-HUB_BASE and event[1]<8192,"hub epoch observation")
            previous=(world,uid);result[previous]=(epoch,observed,event);continue
        access=uid<-(1<<30)
        path=-(1<<30)<=uid<-(1<<29)
        require((observed and event[5]==((uid+(1<<30))//8 if path else uid+(1<<31) if access else abs(uid)) and ((valid_path(event) and path_key(event[5],event[14])==uid) if path else valid_access(event) if access else valid_rescue(event) if uid<0 else event[2] in (1,2,3,4,5,8,12,13)) and event[1]<8192)
                or (uid>0 and not observed and not any(event)),"epoch observation")
        if observed and event[2]==13: require(valid_nutrition(event),"nutrition epoch grammar")
        previous=(world,uid)
        result[previous]=(epoch,observed,event)
    return result

def proof(data, commands_out=None, hub_out=None, hub_offsets=None, transfers=None, legacy=None, life_out=None, environment_out=None):
    crc(data)
    magic, version, base, final, count = struct.unpack_from("<4s4I", data)
    require(magic in (b"FEP3",b"FPT1") and version==1 and count<=8192 and base+final<=len(data)-24, "proof framing")
    p=20+base
    limit=len(data)-4-final
    rotations=events=0
    for _ in range(count):
        require(p+56<=limit,"short command")
        wire_op=struct.unpack_from("<I",data,p)[0]
        op={27:16,28:9,29:24,30:24,31:23,33:24,34:24,39:24,40:24,48:24,44:23,45:23,46:23,47:23}.get(wire_op,wire_op)
        units=struct.unpack_from("<I",data,p+48)[0]
        world=struct.unpack_from("<Q",data,p+4)[0]
        if op in (10,11,12,13,14,15,16,17,18,20,22,24,25):
            world, a, b, c = struct.unpack_from("<4Q", data, p+4)
            require(world and not c and not units and ((op in (10,12,13,14,15,16,17,18,20,22,24,25) and not a and not b) or (op==11 and a and b)), "structural command")
        if op in (15,16,17,18,20,22,24,25):
            require(not any(struct.unpack_from("<3i",data,p+36)),"certificate/consolidation position")
        if op in (9,19,21,23):
            world, action, b, c = struct.unpack_from("<4Q", data, p+4)
            require(world and 1<=action<=6 and (((action==1 if wire_op==46 else action in (4,6)) and 0<b<=2147483647 and min(struct.unpack_from("<3i",data,p+36))>=0) if wire_op in (46,47) else not b) and not c and not units, "environmental command")
        if wire_op==45 and environment_out is not None:environment_out.append((world,action,struct.unpack_from("<3i",data,p+36)))
        if wire_op==47 and life_out is not None:life_out.append((world,action,b,struct.unpack_from("<3i",data,p+36)))
        if op in (26,32,35):
            world, action, b, c=struct.unpack_from("<4Q",data,p+4)
            require(world and action in (1,2) and not b and not c and not units and min(struct.unpack_from("<3i",data,p+36))>=0,"geological hub command")
            if hub_out is not None: hub_out.append((world,action,struct.unpack_from("<3i",data,p+36)))
            if hub_offsets is not None: hub_offsets.append(p)
        if wire_op in (41,42,48):
            require(world and not any(struct.unpack_from("<3Q3iI",data,p+12)),"connected authority command")
        if wire_op==43:
            world,action,epoch,c=struct.unpack_from("<4Q",data,p+4);at=struct.unpack_from("<3i",data,p+36)
            require(world and action in (1,2) and not c and not units and min(at)>=0,"guarded hub command")
            if life_out is not None:life_out.append((world,action,epoch,at))
            if hub_out is not None:hub_out.append((world,action,at))
        if wire_op in (3,4,5) and legacy is not None:
            source,request,item,dest=struct.unpack_from("<4Q",data,p+4)
            legacy.append((wire_op,source,dest,request,item,struct.unpack_from("<3i",data,p+36)))
        if wire_op in (36,37,38):
            source,request,item,dest=struct.unpack_from("<4Q",data,p+4)
            at=struct.unpack_from("<3i",data,p+36)
            require(source and dest and source!=dest and request and not units and
                    ((item and min(at)>=0) if wire_op==36 else (not item and not any(at))),"connected custody command")
            if transfers is not None: transfers.append((wire_op,source,dest,request,item,at))
        p+=52+32*units
        require(1<=wire_op<=48 and units<=64 and p+4<=limit,"command")
        n=struct.unpack_from("<I",data,p)[0]
        p+=4
        require(n>=8 and p+n<=limit,"receipt")
        trace, production=struct.unpack_from("<II",data,p)
        fixed=8+60*trace+73*production
        require(n>=fixed and (op in (12,13,14,16,17,18,20,22,24,25) or n==fixed),"receipt row sizes")
        if op in (15,26,32,35,36,37,38,41):
            require(not trace and not production and n==8,"certification receipt")
        all_rows=[struct.unpack_from("<2I13i",data,p+8+60*i) for i in range(trace)]
        native_rows=all_rows
        if wire_op in (45,46,47):
            path_seen=False
            for row in all_rows:
                if row[2]==16:path_seen=True
                else:require(not path_seen,"native environmental row after path receipt")
        if wire_op in (27,28,29,30,31,33,34,39,40,44,45,46,47,48):
            kind=20 if wire_op in (33,34,39,40,44,45,46,47,48) else 19 if wire_op in (29,30) else 18
            cut=next((i for i,r in enumerate(all_rows) if r[2]==kind),len(all_rows))
            ordered=wire_op in (39,40,44,45,46,47,48)
            native_rows=([r[:1]+(j,)+r[2:] for j,r in enumerate(r for r in all_rows if r[2]!=kind)] if ordered else all_rows[:cut])
            topology_rows=([r for r in all_rows if r[2]==kind] if ordered else all_rows[cut:])
            last=-1;phase=-1
            if ordered:
                # Synthesized terminal rows (8/16) must follow the native chronology.
                terminal=False
                for r in all_rows:
                    if r[2] in (8,16): terminal=True
                    if r[2]==20: require(not terminal,"mutation after terminal observation")
            require(all(r[1]==j for j,r in enumerate(all_rows)) and len({r[0] for r in all_rows})<=1,"topology sequence")
            require(not any(r[2] in (18,19,20) for r in native_rows),"misplaced topology receipt")
            for r in topology_rows:
                require(r[2]==kind and (wire_op not in (44,45,46,47) or r[3]==1) and (1<=r[3]<=9 if kind in (19,20) else r[3]==0) and r[3]>=phase,"native topology phase")
                if r[3]!=phase: phase=r[3];last=-1
                require((r[4]>=0 if kind==20 else r[4]>last) and r[5]==r[4]+1 and r[6:8]==(0,0)
                    and r[8:10] in ((0,1),(1,0)) and r[10:15]==(0,0,-1,-1,0),"native topology receipt")
                require(not native_rows or r[0]==native_rows[0][0],"topology tick")
                last=r[4]
                if hub_out is not None: hub_out.append((world,1 if r[9] else 2,r[4]))
        else: require(not any(r[2] in (18,19,20) for r in all_rows),"unexpected topology receipt")
        if wire_op in (42,43):
            require(not production and all(valid_hub_event(r) and r[2]==21 and r[1]==j for j,r in enumerate(all_rows)),"hub lifetime receipt")
            if wire_op==42:require(all(r[3]==1 and r[8:10]==(1,1) for r in all_rows) and len({r[4] for r in all_rows})==len(all_rows),"hub baseline")
            else:require(len(all_rows)==1 and all_rows[0][3]==2 and all_rows[0][8:10]==((0,1) if action==1 else (1,0)),"hub edit witness")
        else:require(not any(r[2]==21 for r in all_rows),"unexpected hub lifetime receipt")
        if commands_out is not None:
            commands_out.append((wire_op,world,all_rows))
        if op in (22,23,24,25):
            path_groups(native_rows,op==23,op in (24,25))
        if wire_op==47:
            rows=[r for r in all_rows if r[2]!=16]
            require(not production and len(rows)==2,"fluid admission length")
            h,a=rows
            require(h[2]==20 and h[8:10]==(0,1) and a[2:4]==(12,0) and h[4]==a[4] and a[5]>0
                and a[6:10]==(4,4,0,1) and a[10:14]==(0,b,-1,h[4]) and not a[14],"fluid admission chronology")
        elif wire_op==46:
            rows=[r for r in all_rows if r[2]!=16]
            require(not production and len(rows)==4,"bridge cycle length")
            h,a,q,r=rows
            require([v[2] for v in rows]==[20,12,12,20] and h[8:10]==(0,1) and r[8:10]==(1,0)
                and h[4]==a[4]==q[4]==r[4] and a[5]==q[5]>0
                and a[6:10]==(4,4,0,1) and q[6:10]==(4,4,1,0)
                and a[10:14]==(0,b,-1,h[4]) and q[10:14]==(b,0,h[4],-1),"bridge cycle chronology")
        elif op in (19,21,23):
            rows=native_rows
            require(not production and all(row[1]==j for j,row in enumerate(rows)),"environment receipt ordering")
            seen=set()
            for row in rows:
                kind=row[2]
                if kind==16 and op==23: continue
                key=(kind,row[3] if kind==15 else 0,row[5])
                require(key not in seen,"duplicate environmental release");seen.add(key)
                if kind==14:
                    require(valid_rescue(row) and row[8:10]==(1,0) and not row[14],"environment rescue release")
                elif kind==15:
                    require(valid_access(row),"environment access grammar")
                    require(1<=row[3]<=3 and row[4]>=0 and row[5]>0 and row[6]>=0 and row[7]==0 and row[8:10]==(1,0) and row[10]>0 and row[10]!=row[5] and row[11]==0 and row[12]==row[4] and row[13]==-1 and row[14]==0,"environment access release")
                elif kind==13:
                    require(valid_nutrition(row) and row[8]==9 and row[9] in (0,3),"environment nutrition release")
                else:
                    require(kind==(12 if wire_op==45 else 8) and row[5]>0 and row[6]==row[7] and row[8] in (1,2,13) and row[9] in (0,3) and row[11]==0 and row[13]==-1,"environment structural release")
        variable_events=0
        if op in (10,12,13,14,16,17,18,20,22,24,25):
            rows=native_rows
            recipes={3:([1],3),4:([2,5],6),5:([5,6],7)}
            if op in (12,13,14,16,17,18,20,22,24,25):
                recipes[6]=([3,3,6],4)
            completion={}
            basalt_used=set()
            known_mass={}; retired=set()
            custody={}
            rescues={}
            accesses={}
            def active(state): return state in (1,2)
            def cust_tuple(state,worker,dest,site):
                return worker>0 and dest==site if active(state) else state in (0,3,4,13) and worker==0 and dest==-1
            if op in (13,14,16,17,18,20,22,24,25):
                require(all(r[1]==j for j,r in enumerate(rows)), "chronological sequence")
            i=0
            while i<len(rows):
                out=rows[i];i+=1
                if out[2]==8:
                    if op in (14,16,17,18,20,22,24,25):
                        heartbeat=out[8]==out[9] and active(out[9]) and out[10]==out[11]>0 and out[12]==out[13]==out[4]
                        endpoint=all(s not in ((1,2,9,13) if op in (17,18,20,22,24,25) else (1,2,13)) for s in out[8:10]) and (out[8],out[10],out[12])!=(out[9],out[11],out[13])
                        require((heartbeat or endpoint) and out[5] not in custody and out[5] not in retired,"continuous heartbeat / non-haul endpoint")
                    continue
                if out[2]==17:
                    require(op in (24,25) and valid_path(out[:2]+(16,)+out[3:]),"native admission geometry");continue
                if out[2]==16:
                    require(op in (22,24,25) and valid_path(out),"native path row");continue
                if out[2]==15:
                    require(op in (20,22,24,25) and valid_access(out),"native access row")
                    old=(out[8],out[10],out[12],out[6]);new=(out[9],out[11],out[13],out[7])
                    prior=accesses.get(out[5]);require(prior is None or (prior[1]==old and (not old[0] or prior[0]==out[3])),"access custody ordering")
                    accesses[out[5]]=(out[3],new);continue
                if out[2]==14:
                    require(op in (18,20,22,24,25) and valid_rescue(out),"native rescue row")
                    old=(out[8],out[10],out[12],out[6]);new=(out[9],out[11],out[13],out[7])
                    require(rescues.get(out[5],old)==old,"rescue custody ordering")
                    rescues[out[5]]=new
                    continue
                if out[2]==13:
                    require(op in (17,18,20,22,24,25) and valid_nutrition(out) and out[5] not in retired,"native nutrition row")
                    old=(out[8],out[10],out[12]);new=(out[9],out[11],out[13])
                    require(custody.get(out[5],old)==old,"nutrition custody ordering")
                    custody[out[5]]=new
                    if out[9]==4: retired.add(out[5])
                    continue
                if out[2]==12:
                    require(op in (14,16,17,18,20,22,24,25) and out[3]==0 and out[4]>=0 and out[5]>0 and out[6]==out[7] and out[14]==0 and out[5] not in retired,"native custody row")
                    a,b=out[8:10]
                    require(cust_tuple(a,out[10],out[12],out[4]) and cust_tuple(b,out[11],out[13],out[4]),"native custody tuple")
                    require((a in (0,3) and b in (1,13)) or (a==13 and b in (1,0,3)) or (a==1 and b in (2,0,3)) or (a==2 and b in (13,0,3,4)),"native custody transition")
                    require(not (a==1 and b==2) or out[10]==out[11],"pickup worker")
                    require(b!=4 or (i<len(rows) and rows[i][2]==9 and rows[i][5]==out[5]),"merge retirement link")
                    old=(a,out[10],out[12]);new=(b,out[11],out[13])
                    require(custody.get(out[5],old)==old,"native custody ordering")
                    custody[out[5]]=new
                    continue
                if out[2]==9:
                    require(op in (12,13,14,16,17,18,20,22,24,25) and out[3]==0 and out[5]>0 and out[14]>0 and out[5]!=out[14] and out[6:8]==(1,1), "basalt merge binding")
                    require(1<=out[8]<=6 and 1<=out[9]<=6 and out[12]==min(out[8],7-out[9]) and 0<=7*out[13]<=330*out[12], "basalt merge mass/energy")
                    if op in (13,14,16,17,18,20,22,24,25):
                        donor,receiver=out[5],out[14]
                        require(donor not in retired and receiver not in retired and known_mass.get(donor,out[8])==out[8] and known_mass.get(receiver,out[9])==out[9],"chronological merge state")
                        known_mass[donor]=out[8]-out[12];known_mass[receiver]=out[9]+out[12]
                        if op in (14,16,17,18,20,22,24,25):
                            require(custody.get(donor)==(0 if known_mass[donor] else 4,0,-1),"merge custody release")
                        if not known_mass[donor]: retired.add(donor)
                    continue
                if out[2]==11:
                    require(op in (12,13,14,16,17,18,20,22,24,25) and out[3]==0 and out[4]>=0 and out[5]>0 and out[14]>=0 and out[7]==1 and out[6]==int(out[8]>0), "geological UID/site")
                    require(0<=out[8]<out[9]<=7 and out[12]==out[9]-out[8] and 0<=out[13]<=125000 and out[10:12]==(0,0), "geological mass/energy")
                    if op in (13,14,16,17,18,20,22,24,25):
                        uid=out[5]
                        require(uid not in retired and (out[8]!=0 or uid not in known_mass) and known_mass.get(uid,out[8])==out[8],"chronological harvest state")
                        known_mass[uid]=out[9]
                    continue
                if out[2]==10:
                    require(op in (12,13,14,16,17,18,20,22,24,25) and out[14] in completion and out[5] not in basalt_used and out[8]==7 and out[12]==7 and out[6]==1, "basalt production mass")
                    product,ins=completion[out[14]]
                    require(out[3:5]==product[3:5] and out[7]==product[7] and any(r[5]==out[5] and r[6]==1 and r[13]==out[13] for r in ins), "basalt production UID/energy")
                    basalt_used.add(out[5])
                    continue
                require(out[2]==6 and out[3] in recipes,"structural completion")
                materials,product=recipes[out[3]]
                count_inputs=out[14]
                require(count_inputs==len(materials) and out[7]==product and i+count_inputs<=len(rows),"recipe cardinality")
                inputs=rows[i:i+count_inputs];i+=count_inputs
                require(all(r[2]==7 and r[3]==out[3] and r[4]==out[4] and r[0]==out[0] and r[14]==out[5] and r[13]>=0 for r in inputs),"input/output links")
                require(sorted(r[6] for r in inputs)==materials and len({r[5] for r in inputs})==count_inputs and all(r[5]!=out[5] for r in inputs),"recipe materials/UIDs")
                require(out[13]==sum(r[13] for r in inputs)//count_inputs,"event enthalpy")
                if op in (13,14,16,17,18,20,22,24,25):
                    require(out[5] not in known_mass and out[5] not in retired and out[5] not in completion,"chronological fresh output")
                    known_mass[out[5]]=0
                    for row in inputs:
                        require(row[5] not in retired and known_mass.get(row[5],0) in (0,7),"chronological consumption")
                        if op in (14,16,17,18,20,22,24,25):
                            old=(row[8],row[10],row[12])
                            require(old[0] in (1,2,13) and custody.get(row[5],old)==old and row[9]==4 and row[11]==0,"production custody")
                        retired.add(row[5])
                completion[out[5]]=(out,inputs)
            if op in (12,13,14,16,17,18,20,22,24,25):
                require(not production and n>=fixed+4,"variable receipt header")
                cursor=p+fixed
                count_var=struct.unpack_from("<I",data,cursor)[0];cursor+=4
                require(count_var<=len(completion),"variable receipt count")
                used=set()
                for _ in range(count_var):
                    require(cursor+48<=p+n,"variable receipt truncated")
                    wid,tick,recipe,worker,site,material,uid,identity,enthalpy,inputs_n=struct.unpack_from("<QI5iQ2I",data,cursor);cursor+=48
                    require(wid==world and worker>0 and identity and uid in completion and uid not in used,"variable output binding")
                    used.add(uid);out,ins=completion[uid]
                    require((tick,recipe,site,material,enthalpy,inputs_n)==(out[0],out[3],out[4],out[7],out[13],out[14]) and cursor+20*inputs_n<=p+n,"variable output fields")
                    ids=set()
                    for row in ins:
                        item,in_uid,in_material,in_heat=struct.unpack_from("<QiiI",data,cursor);cursor+=20
                        require(item and item!=identity and item not in ids and (in_uid,in_material,in_heat)==(row[5],row[6],row[13]),"variable input binding")
                        ids.add(item)
                    variable_events+=1+inputs_n
                require(cursor==p+n,"variable receipt trailing bytes")
        if op in (9,11):
            require(not production, "release command production")
            for row in native_rows:
                require(row[2]==8 and row[8] in (1,2,9,13) and row[9] in (0,3) and row[11]==0 and row[13]==-1,"release endpoint")
            if op==11:
                require(trace,"empty cancellation")

        events+=trace+production+variable_events
        rotations+=op==8
        p+=n
    require(p==limit,"trailing command bytes")
    return magic,data[20:20+base],data[limit:-4],count,events,rotations

def custody_rows(image):
    _,version,_,_,inner,items,n=struct.unpack_from("<4sHHQIII",image)
    require(1<=version<=5,"connected custody ledger version")
    start=28+inner+22*items;size=71 if version>=4 else 70 if version==3 else 65
    return {struct.unpack_from("<Q",image,start+size*j)[0]:image[start+size*j:start+size*(j+1)].ljust(71,b"\0") for j in range(n)}

def lifetime_command(expected,wire,world,rows,life_iter,archive):
    marker=(world,LIFETIME)
    if wire==42:
        require(marker not in expected and (world,-(1<<29)+2) in expected,"hub lifetime promotion")
        expected[marker]=(1,0,(0,)*15)
    if marker not in expected:
        require(wire not in (43,44,45,46,47,48),"missing hub lifetime authority");return
    require(wire not in (32,35),"mandatory hub lifetime downgrade")
    if (world,ENV_ORDER) in expected:require(wire!=31,"mandatory environmental order downgrade")
    if (world,ENV_CAUSAL) in expected:require(wire not in (31,44),"mandatory environmental causality downgrade")
    if wire in (44,45,46,47):expected[(world,ENV_ORDER)]=(1,0,(0,)*15)
    if wire in (45,46,47):expected[(world,ENV_CAUSAL)]=(1,0,(0,)*15)
    if wire==43:
        w,action,epoch,at=next(life_iter);dims,_=native_hub_state(archive,w);x,y,z=at
        require(0<=x<dims[0] and 0<=y<dims[1] and 0<=z<dims[2],"hub edit bounds")
        site=x+dims[0]*(y+dims[1]*z)
        require(w==world and rows[0][4]==site and expected.get((w,HUB_BASE+site),(0,0,()))[0]==epoch,"stale hub epoch")
    if wire==47:
        w,action,worker,at=next(life_iter);dims,_=native_hub_state(archive,w);x,y,z=at
        require(w==world and 0<=x<dims[0] and 0<=y<dims[1] and 0<=z<dims[2] and rows[0][4]==x+dims[0]*(y+dims[1]*z),"fluid admission location")
    hub_rows=[r for r in rows if r[2] in (18,20,21)]
    if hub_rows:
        dims,_=native_hub_state(archive,world)
        require(all(0<=r[4]<dims[0]*dims[1]*dims[2] for r in hub_rows),"hub lifetime event bounds")
    for r in hub_rows:
        key=(world,HUB_BASE+r[4]);prior=expected.get(key)
        require((prior is None and r[8:10]==(1,1)) if wire==42 else (prior[2][9] if prior else 0)==r[8],"hub epoch predecessor")
        expected[key]=((prior[0] if prior else 0)+1,1,r)

def verify(previous, segment, current, trusted_previous, expected_head, exact_hub_membership=False):
    require(digest(current)==expected_head,"head")
    generation, commands, events, parent, proof_hash, state=checkpoint(current)
    records=[];hubs=[];transfers=[];legacy=[];life=[]
    magic, baseline, end, count, event_count, rotations=proof(segment,records,hubs,transfers=transfers,legacy=legacy,life_out=life)
    final_custody=custody_rows(state)
    legacy_iter=iter(legacy)
    def legacy_endpoints(command):
        op,source,dest,request,item,at=command
        row=final_custody.get(request);require(row is not None,"legacy transfer receipt")
        endpoints=struct.unpack_from("<QQ",row,16)
        if op==3: require(endpoints==(source,dest),"legacy departure endpoints")
        return endpoints
    require(proof_hash==digest(segment) and state==end,"proof digest/endpoint")
    if previous is None:
        require(magic==b"FEP3" and parent==bytes(32) and baseline[:4]==b"FEP2","genesis")
        old_gen=old_commands=old_events=0
        markers=set();topology=set();mutations=set();ordered=set();connected=set();transfer_iter=iter(transfers);lifetime_expected={};life_iter=iter(life)
        for wire_op,world,rows in records:
            if world in topology: require(wire_op not in (2,6,7,9,10,11,12,13,14,16,17,18,19,20,21,22,23,24,25,26,27,28,29),"mandatory topology downgrade")
            if wire_op in (36,37,38):
                _,source,dest,*_=next(transfer_iter)
                require(source in topology and dest in topology,"connected endpoint authority")
            if wire_op in (3,4,5): require(not (set(legacy_endpoints(next(legacy_iter)))&connected),"mandatory connected custody downgrade")
            if wire_op==29: topology.add(world);markers.add(world)
            if wire_op in (39,40,41,48): require(world in topology,"missing topology promotion")
            if wire_op==39:
                require(world not in ordered,"duplicate ordered authority")
                ordered.add(world);mutations.add(world)
            if wire_op==39:lifetime_expected[(world,-(1<<29)+2)]=(1,0,(0,)*15)
            lifetime_command(lifetime_expected,wire_op,world,rows,life_iter,current)
            if wire_op in (40,48): require(world in ordered,"missing ordered authority")
            if wire_op==34: require(world not in ordered,"mandatory ordered downgrade")
            if wire_op in (46,47,48): require(world in connected,"bridge cycle connected authority")
            if wire_op==41:
                require(world not in connected,"duplicate connected authority");connected.add(world)
            if wire_op in (30,31,32,33,34,35,36,37,38): require(world in topology,"missing topology promotion")
            if world in mutations: require(wire_op not in (30,33),"mandatory mutation downgrade")
            if wire_op==33: mutations.add(world)
            if wire_op==34: require(world in mutations,"missing mutation promotion")
            op={27:16,28:9,29:24,30:24,31:23,33:24,34:24,39:24,40:24,48:24,44:23,45:23,46:23,47:23}.get(wire_op,wire_op)
            if world in markers: require(op not in (2,6,7,9,10,11,12,13,14,16,17,18,19,20,21,22,25,26),"mandatory geometry downgrade")
            if op==25: markers.add(world)
        require(markers=={w for w,k in epoch_rows(current) if k==-(1<<31)},"genesis geometry marker continuity")
        require(topology=={w for w,k in epoch_rows(current) if k==-(1<<29)},"genesis topology marker continuity")
        require(mutations=={w for w,k in epoch_rows(current) if k==-(1<<29)+1},"genesis mutation marker continuity")
        require(ordered=={w for w,k in epoch_rows(current) if k==-(1<<29)+2},"genesis ordered marker continuity")
        require(connected=={w for w,k in epoch_rows(current) if k==-(1<<29)+3},"genesis connected marker continuity")
        require({k:v for k,v in lifetime_expected.items() if hub_epoch_key(k[1]) or k[1] in (LIFETIME,ENV_ORDER,ENV_CAUSAL)}=={k:v for k,v in epoch_rows(current).items() if hub_epoch_key(k[1]) or k[1] in (LIFETIME,ENV_ORDER,ENV_CAUSAL)},"genesis hub lifetime continuity")
    else:
        require(digest(previous)==trusted_previous==parent==baseline and magic==b"FPT1","ancestry")
        old_gen,old_commands,old_events,*_,old_state=checkpoint(previous)
        expected=epoch_rows(previous)
        covered={w for op,w,_ in records if op in (26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48)}|{w for w,k in expected if k==-(1<<29)}
        # Reconcile covered worlds even alongside unrelated legacy ticks.
        # Global settlements have no world in their wire command, so retain
        # conservative segment scope for segments that contain transfers.
        covered|={b for _,_,b,*_ in transfers}
        safe=(1,8,15,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48)
        if exact_hub_membership:
            hub_edits(previous,current,hubs,covered)
        else:
            # Legacy commands may alter endpoint native state without the
            # newer custody witness. Exclude only their actual endpoints.
            legacy_worlds={w for t in legacy for w in legacy_endpoints(t)}
            exact={w for w in covered-legacy_worlds if all(op in safe or other!=w for op,other,_ in records)}
            if exact: hub_edits(previous,current,[e for e in hubs if e[0] in exact],exact)
        masses={}
        frontiers=certified_ledger(old_state,masses) if old_state[4:6]==b"\x05\x00" else {}
        newly_certified=set()
        eligible_new=set()
        transfer_iter=iter(transfers);life_iter=iter(life)
        escrow={request:struct.unpack_from("<QQ",row,16) for request,row in custody_rows(old_state).items() if row[64]==1}
        for wire_op,world,rows in records:
            topology=(world,-(1<<29))
            if topology in expected: require(wire_op not in (2,6,7,9,10,11,12,13,14,16,17,18,19,20,21,22,23,24,25,26,27,28,29),"mandatory topology downgrade")
            mutation=(world,-(1<<29)+1)
            if mutation in expected: require(wire_op not in (30,33),"mandatory mutation downgrade")
            ordered=(world,-(1<<29)+2);connected=(world,-(1<<29)+3)
            if wire_op in (46,47,48): require(connected in expected,"bridge cycle connected authority")
            if ordered in expected: require(wire_op not in (34,39),"mandatory ordered downgrade")
            if wire_op in (39,40,41,48):
                require(topology in expected,"missing topology promotion")
                if wire_op==39:
                    expected[mutation]=(1,0,(0,)*15);expected[ordered]=(1,0,(0,)*15)
                if wire_op in (40,48): require(ordered in expected,"missing ordered authority")
                if wire_op==41:
                    require(connected not in expected,"duplicate connected marker")
                    require(all(world not in pair or all((endpoint,-(1<<29)) in expected for endpoint in pair) for pair in escrow.values()),"connected promotion strands escrow")
                    expected[connected]=(1,0,(0,)*15)
            lifetime_command(expected,wire_op,world,rows,life_iter,current)
            if wire_op in (3,4,5):
                command=next(legacy_iter);pair=legacy_endpoints(command)
                require(all((w,-(1<<29)+3) not in expected for w in pair),"mandatory connected custody downgrade")
                if wire_op==3:escrow[command[3]]=pair
                else:escrow.pop(command[3],None)
            if wire_op==32:
                # Item/nutrition observations can be superseded by proof-only
                # completion rows; their last token is not live custody.
                # Native replay checks all item states and actor inventories.
                require(not any(k[0]==world and v[1] and v[2][2] in (14,15,16) and v[2][9]==1 for k,v in expected.items()),"combined quiet edit live actor epoch")
            if wire_op in (36,37,38):
                _,source,dest,request,*_=next(transfer_iter)
                require(topology in expected and (dest,-(1<<29)) in expected and source==world,"connected endpoint authority")
                if wire_op==36:escrow[request]=(source,dest)
                else:escrow.pop(request,None)
            if wire_op in (32,33,34,35):
                require(topology in expected and (world in frontiers or world in newly_certified),"uncertified mutation topology")
                if wire_op==33: expected[mutation]=(1,0,(0,)*15)
                if wire_op==34: require(mutation in expected,"missing mutation promotion")
            if wire_op in (29,30,31):
                require(world in frontiers or world in newly_certified,"uncertified phase topology")
                require((topology not in expected) if wire_op==29 else (topology in expected),"topology promotion continuity")
                if wire_op==29:
                    expected[topology]=(1,0,(0,)*15)
                    expected[(world,-(1<<31))]=(1,0,(0,)*15)
            if wire_op in (27,28):
                require(world in frontiers or world in newly_certified,"uncertified hub topology")
                require(not any(k[0]==world and v[1] and v[2][2] in (13,14,15) for k,v in expected.items()),"topology bypasses actor authority")
            op={27:16,28:9,29:24,30:24,31:23,33:24,34:24,39:24,40:24,48:24,44:23,45:23,46:23,47:23}.get(wire_op,wire_op)
            marker=(world,-(1<<31))
            if marker in expected:
                require(op not in (2,6,7,9,10,11,12,13,14,16,17,18,19,20,21,22,25,26),"mandatory geometry downgrade")
            if op==25: expected[marker]=(1,0,(0,)*15)
            if op==26: require(world in frontiers or world in newly_certified,"uncertified geological hub edit")
            known_paths={key:val for key,val in expected.items() if key[0]==world and -(1<<30)<=key[1]<-(1<<29)}
            if known_paths:
                require(op not in (2,9,10,12,13,14,16,17,18,19,20,21,26),"legacy command bypasses path authority")
                if op in (22,23,24,25):
                    witnessed={ (world,path_key(row[5],row[14])) for row in rows if row[2]==16 }
                    require(all(not val[2][9] or key in witnessed for key,val in known_paths.items()),"missing live path predecessor")
            structural=any(key[0]==world and value[2][2] in (8,12) for key,value in expected.items())
            if op in (2,10,12,13,14,15,16,17,18,20,22,24,25): eligible_new.add(world)
            if op==15:
                require(world not in frontiers and world not in newly_certified,"duplicate certificate")
                newly_certified.add(world)
            for row in rows:
                kind=row[2]
                if kind==9 and op in (2,10,12,13,14,16,17,18,20,22,24,25) and world in frontiers:
                    frontiers[world]+=1
                if op in (2,10,12,13,14,16,17,18,20,22,24,25) and kind in (9,11):
                    donor=(world,row[5])
                    if donor in masses:
                        require(masses[donor]==row[8],"certified donor/harvest mass")
                        masses[donor]=row[8]-row[12] if kind==9 else row[9]
                    receiver=(world,row[14])
                    if kind==9 and receiver in masses:
                        require(masses[receiver]==row[9],"certified receiver mass")
                        masses[receiver]=row[9]+row[12]
                if kind>=6 and not (kind==12 and (wire_op in (45,46,47) or op in (14,16,17,18,20,22,24,25))) and not (kind==13 and op in (17,18,19,20,21,22,23,24,25)) and not (kind==14 and op in (18,19,20,21,22,23,24,25)) and not (kind==15 and op in (20,21,22,23,24,25)) and not (kind==16 and op in (22,23,24,25)) and (kind!=8 or (op not in (10,12,13,14,16,17,18,19,20,21,22,23,24,25) and not structural)):
                    continue
                key=(world,path_key(row[5],row[14]) if kind==16 else access_key(row[5]) if kind==15 else -row[5] if kind==14 else row[5])
                prior=expected.get(key)
                if kind==16 and prior:
                    old=prior[2];require(prior[1] and old[2]==16 and (old[9],old[11],old[13])==(row[8],row[10],row[12]) and (not row[8] or (old[7],old[3])==(row[6],row[3])),"cross-command path predecessor")
                if kind==15 and prior:
                    old=prior[2];require(prior[1] and old[2]==15 and (old[9],old[11],old[13],old[7])==(row[8],row[10],row[12],row[6]) and (not row[8] or old[3]==row[3]),"cross-command access predecessor")
                if kind==14 and prior:
                    old=prior[2]
                    require(prior[1] and old[2]==14 and (old[9],old[11],old[13],old[7])==(row[8],row[10],row[12],row[6]),"cross-command rescue predecessor")
                # A native custody transition or explicit release must start
                # at the last certified structural tuple, not merely end at
                # a valid tuple with a correctly incremented counter.
                if prior and prior[1] and prior[2][2] in (8,12,13) and (kind in (12,13) or (kind==8 and op in (9,11,19,21,23))):
                    old=prior[2]
                    require((old[9],old[11],old[13])==(row[8],row[10],row[12]),"cross-command custody predecessor")
                expected[key]=(expected.get(key,(0,0,()))[0]+1,1,row)
        require(expected==epoch_rows(current),"reservation epoch continuity")
        if transfers:
            old_rows=custody_rows(old_state);new_rows=final_custody
            pending={};certified_iter=iter(transfers);old_iter=iter(legacy)
            for wire_op,_,_ in records:
                if wire_op not in (3,4,5,36,37,38):continue
                op,source,dest,request,item,at=next(certified_iter if wire_op>=36 else old_iter)
                row=new_rows.get(request)
                require(row is not None,"custody receipt")
                if op>=36: require(struct.unpack_from("<QQ",row,16)==(source,dest),"connected receipt endpoints")
                if op in (3,36):
                    require(request not in old_rows and request not in pending and struct.unpack_from("<Q",row,8)[0]==item and struct.unpack_from("<3i",row,52)==at,"connected departure receipt")
                    pending[request]=1
                else:
                    prior=old_rows.get(request)
                    require(pending.get(request,prior[64] if prior else 0)==1,"connected settlement predecessor")
                    if prior is not None:
                        require(prior[:36]==row[:36] and prior[40:64]==row[40:64] and prior[65:]==row[65:],"connected immutable receipt")
                    pending[request]=2 if op in (4,37) else 3
            require(all(new_rows[r][64]==stage for r,stage in pending.items()),"connected settlement endpoint")
        current_masses={}
        current_frontiers=certified_ledger(state,current_masses) if state[4:6]==b"\x05\x00" else {}
        require(all(current_frontiers.get(w)==v for w,v in frontiers.items()),"geological frontier continuity")
        require(newly_certified<=current_frontiers.keys(),"missing explicit certificate")
        require(current_frontiers.keys()-frontiers.keys()<=eligible_new,"uncommanded geological certificate")
        require(all(current_masses.get(k)==v for k,v in masses.items()),"geological binding continuity")
    lifetime_endpoint(current,epoch_rows(current))
    require((generation,commands,events)==(old_gen+rotations+1,old_commands+count,old_events+event_count),"counters")

def main(prefix):
    if prefix.endswith("fe056-product"):
        root=prefix.removesuffix("fe056-product")+"fe055-integrated"
        a=Path(root+"-final.fpa").read_bytes();b=Path(prefix+".fpa").read_bytes();p=Path(prefix+".fpt").read_bytes()
        verify(a,p,b,digest(a),digest(b))
        rows=[];proof(p,rows)
        require(rows[0][:2]==(45,5) and all(op==40 and w==5 for op,w,_ in rows[1:]),"causal release followed exclusively by native production ticks")
        coal=[(op,r[4],r[8],r[9]) for op,w,rr in rows for r in rr if r[2]==12 and r[5]==3]
        require(coal[:2]==[(45,1114,13,0),(40,1195,0,13)] and all(r[1]==1195 for r in coal[1:]),"same coal released and acquired by competing forge")
        complete=[r for op,w,rr in rows for r in rr if r[2]==6]
        require(sorted(r[3] for r in complete)==[3,5] and sorted(r[5] for op,w,rr in rows for r in rr if r[2]==7)==[1,3,4],"exact stone and forge completions and consumption")
        mass=[r for op,w,rr in rows for r in rr if r[2]==10]
        require(len(mass)==1 and mass[0][5]==1 and mass[0][8]==7 and mass[0][14]==next(r[5] for r in complete if r[3]==3),"native geological receipt")
        print("FE-056 independent integrated causal release, competing forge and geological product PASS")
        return
    if prefix.endswith("fe056-repeat"):
        root=prefix.removesuffix("fe056-repeat")+"fe054-dry"
        a=Path(root+"-final.fpa").read_bytes();b=Path(prefix+"-wet.fpa").read_bytes();c=Path(prefix+"-final.fpa").read_bytes()
        p=Path(prefix+"-wet.fpt").read_bytes();q=Path(prefix+"-final.fpt").read_bytes()
        verify(a,p,b,digest(a),digest(b));verify(b,q,c,digest(b),digest(c))
        setup=[];events=[];ticks=[];proof(p,setup,environment_out=events);proof(q,ticks)
        require(events[0]==(1,3,(1,4,4)) and all(e==(1,1,(1,4,4)) for e in events[1:]) and len(events)>1 and all(op==45 and w==1 for op,w,_ in setup),"second water/heat exposure only")
        require(all(op==48 and w==1 for op,w,_ in ticks),"native only second recovery")
        hub=[r for op,w,rr in setup+ticks for r in rr if r[2]==20 and r[4]==433]
        require(hub and hub[0][8:10]==(1,0) and epoch_rows(c)[(1,HUB_BASE+433)][0]>=4,"second original hub retirement")
        admissions=[r for op,w,rr in ticks for r in rr if r[2]==20 and r[3]==8 and r[9]==1]
        require(len(ticks)==20 and all(r[8]==0 for r in admissions),"twenty native ticks and valid competing admissions, if present")
        print("FE-056 independent repeated native no-drain hazard contention PASS")
        return
    if prefix.endswith("fe055-dry"):
        a=Path(prefix+"-base.fpa").read_bytes();b=Path(prefix+"-active.fpa").read_bytes()
        p=Path(prefix+"-active.fpt").read_bytes();verify(a,p,b,digest(a),digest(b))
        rows=[];proof(p,rows)
        require(len(rows)==4 and all(op==48 and w==1 for op,w,_ in rows),"four autonomous ticks before dry admission")
        require(epoch_rows(b)[(1,HUB_BASE+433)][0]==2 and epoch_rows(b)[(1,HUB_BASE+433)][2][9]==0,"retired original ledge predecessor")
        # The full FE-054-link successor includes the same four ticks
        # followed by the guarded fifth. Verify exact native kit receipt.
        root=prefix.removesuffix("fe055-dry")+"fe054-dry"
        c=Path(root+"-final.fpa").read_bytes();q=Path(root+"-final.fpt").read_bytes()
        verify(a,q,c,digest(a),digest(c))
        full=[];proof(q,full)
        require(full[:4]==rows and len(full)==5 and full[4][:2]==(48,1),"exact predecessor prefix and fifth tick")
        events=full[-1][2]
        k=next(i for i,r in enumerate(events) if r[2]==20 and r[4]==433 and r[9]==1)
        kit=events[k+1]
        require(kit[0]==359 and kit[2]==12 and kit[4]==433 and kit[5]==8 and kit[6:14]==(4,4,0,1,0,1,-1,433),"exact native kit identity, worker and destination")
        require(epoch_rows(c)[(1,HUB_BASE+433)][0]==3,"readmission lifetime")
        print("FE-055 independent exact dry-window predecessor and kit readmission PASS")
        return
    if prefix.endswith("fe055-integrated"):
        a,b,c=(Path(prefix+x+".fpa").read_bytes() for x in ("-base","-active","-final"))
        p,q=(Path(prefix+x+".fpt").read_bytes() for x in ("-active","-final"))
        verify(a,p,b,digest(a),digest(b));verify(b,q,c,digest(b),digest(c))
        rows=[];transfers=[];proof(q,rows,transfers=transfers)
        require([(op,w) for op,w,_ in rows[:7]]==[(40,7),(48,1),(40,5),(40,6),(45,3),(45,4),(45,8)] and [op for op,_,_ in rows[7:]]==[37,38],"nine-command connected arbitration chronology")
        h=[r for r in rows[0][2] if r[2]==11]
        require(len(h)==2 and h[0][5]==h[1][5]==1 and h[0][8]==0 and h[0][9]==h[1][8] and h[1][9]==7,"native harvested mass")
        require([(r[5],r[4],r[8],r[9]) for r in rows[2][2] if r[2]==12]==[(2,1114,0,13),(3,1114,0,13),(2,1114,13,1)],"exact ordered multi-input acquisition")
        require(sorted(r[3] for _,_,rr in rows[3:4] for r in rr if r[2]==6)==[4],"native smelt completion")
        before=epoch_rows(b);after=epoch_rows(c)
        for key,state in (((1,HUB_BASE+409),1),((3,1),9),((4,access_key(1)),1),((8,-1),1)):
            require(before[key][2][9]==state and after[key][2][9]!=state and after[key][0]==before[key][0]+1,"exact ordered reservation release")
        require([t[0] for t in transfers]==[37,38],"connected arrival and cancellation")
        print("FE-055 independent integrated harvest, multi-input, recipes, bridge, nutrition, access, direct rescue and escrow PASS")
        return
    if prefix.endswith("fe054-dry"):
        a,b,c,d=(Path(prefix+x+".fpa").read_bytes() for x in ("-prior","-active","-wet","-final"))
        p,q,z=(Path(prefix+x+".fpt").read_bytes() for x in ("-active","-wet","-final"))
        verify(a,p,b,digest(a),digest(b));verify(b,q,c,digest(b),digest(c));verify(c,z,d,digest(c),digest(d))
        first=[];setup=[];ticks=[];environment=[]
        proof(p,first);proof(q,setup,environment_out=environment);proof(z,ticks)
        require(all(op==48 and w==1 for op,w,_ in first+ticks) and environment==[(1,3,(1,4,4))]+[(1,1,(1,4,4))]*3 and all(op==45 and w==1 for op,w,_ in setup),"native ticks and exactly one water, three heat edits, no drain")
        events=[r for op,w,rr in first+setup+ticks for r in rr if r[2]==20 and r[4]==433]
        require(len(events)==3 and [(r[8],r[9]) for r in events]==[(0,1),(1,0),(0,1)] and events[0][3]==events[-1][3]==8,"same original native ledge admission, retirement, readmission")
        require(epoch_rows(d)[(1,HUB_BASE+433)][2][9]==1 and epoch_rows(d)[(1,HUB_BASE+433)][0]==epoch_rows(b)[(1,HUB_BASE+433)][0]+2,"durable readmitted hub epoch")
        print("FE-054 independent original ledge lifetime and no-drain chronology PASS")
        return
    if prefix.endswith("fe053-natural"):
        a=Path(prefix+"-prior.fpa").read_bytes();b=Path(prefix+"-base.fpa").read_bytes();c=Path(prefix+"-final.fpa").read_bytes()
        p=Path(prefix+"-base.fpt").read_bytes();q=Path(prefix+"-final.fpt").read_bytes()
        verify(a,p,b,digest(a),digest(b));verify(b,q,c,digest(b),digest(c))
        rows=[];environment=[];proof(p,rows,environment_out=environment)
        require(len(rows)==4 and all(op==45 and w==1 for op,w,_ in rows) and environment==[(1,3,(1,4,4))]+[(1,1,(1,4,4))]*3,"exact water and heat setup, no drain")
        rows=[];proof(q,rows)
        require(rows and all(op==48 and w==1 for op,w,_ in rows),"only autonomous native fluid ticks after setup")
        print("FE-053 independent natural fluid command ancestry PASS")
        return
    if prefix.endswith("fe054-rescue"):
        g=Path(prefix+"-genesis.fpa").read_bytes();a=Path(prefix+"-base.fpa").read_bytes();b=Path(prefix+"-final.fpa").read_bytes()
        verify(None,Path(prefix+"-genesis.fep").read_bytes(),g,None,digest(g))
        verify(g,Path(prefix+"-base.fpt").read_bytes(),a,digest(g),digest(a))
        p=Path(prefix+"-final.fpt").read_bytes();verify(a,p,b,digest(a),digest(b))
        before=epoch_rows(a)[(1,-1)];after=epoch_rows(b)[(1,-1)]
        rows=[];proof(p,rows);events=[r for op,w,rr in rows for r in rr if r[2]==14 and r[5]==1]
        require(all(op==45 and w==1 for op,w,_ in rows) and len(events)==1 and events[0][8:10]==(1,0) and events[0][10]==before[2][11] and after[0]==before[0]+1 and after[2][9]==0,"exact connected direct rescue release")
        print("FE-054 independent direct rescue causal lifetime PASS")
        return
    if prefix.endswith(("fe053-arbitration","fe054-multi")):
        g=Path(prefix+"-genesis.fpa").read_bytes();a=Path(prefix+"-base.fpa").read_bytes();b=Path(prefix+"-final.fpa").read_bytes()
        verify(None,Path(prefix+"-genesis.fep").read_bytes(),g,None,digest(g))
        verify(g,Path(prefix+"-base.fpt").read_bytes(),a,digest(g),digest(a))
        p=Path(prefix+"-final.fpt").read_bytes();verify(a,p,b,digest(a),digest(b))
        rows=[];proof(p,rows)
        coal=[(op,r) for op,w,rr in rows for r in rr if r[2]==12 and r[5]==3]
        require([(op,r[4],r[8],r[9]) for op,r in coal[:3]]==[(40,1114,0,13),(45,1114,13,0),(40,1195,0,13)],"free coal acquisition, hazard release and competing acquisition")
        require(all(r[4]==1195 for _,r in coal[2:]),"exclusive subsequent coal reservation")
        completed=[r for op,w,rr in rows for r in rr if r[2]==6]
        require(sorted(r[3] for r in completed)==[3,5],"stone and competing forge completion, no smelt completion")
        consumed=[r for op,w,rr in rows for r in rr if r[2]==7]
        require(sorted(r[5] for r in consumed)==[1,3,4],"exact exclusive input consumption")
        if prefix.endswith("fe054-multi"):
            require([(r[5],r[4],r[8],r[9]) for r in rows[0][2] if r[2]==12]==[(2,1114,0,13),(3,1114,0,13),(2,1114,13,1)],"exact cross-input order on acquisition tick")
            require(all(op in (40,45) and w==1 for op,w,_ in rows),"continuous native authority")
            mass=[r for op,w,rr in rows for r in rr if r[2]==10]
            require(len(mass)==1 and mass[0][5]==1 and mass[0][8]==7 and mass[0][14]==next(r[5] for r in completed if r[3]==3),"exact geological consumption provenance")
        print("Independent free-coal arbitration, hazard release, competing retry, and geological production PASS")
        return
    if prefix.endswith("fe052-connected"):
        a=Path(prefix+"-base.fpa").read_bytes();b=Path(prefix+"-active.fpa").read_bytes();c=Path(prefix+"-final.fpa").read_bytes();d=Path(prefix+"-product.fpa").read_bytes()
        p=Path(prefix+"-active.fpt").read_bytes();q=Path(prefix+"-final.fpt").read_bytes();z=Path(prefix+"-product.fpt").read_bytes()
        verify(a,p,b,digest(a),digest(b));verify(b,q,c,digest(b),digest(c));verify(c,z,d,digest(c),digest(d))
        rows=[];transfers=[];proof(q,rows,transfers=transfers)
        require([(op,w) for op,w,_ in rows[:7]]==[(40,7),(48,1),(40,5),(40,6),(45,3),(45,4),(45,8)] and [op for op,_,_ in rows[7:]]==[37,38],"integrated connected command chronology")
        h=[r for r in rows[0][2] if r[2]==11]
        require(len(h)==2 and {r[4] for r in h}=={1143,1145} and h[0][5]==h[1][5]==1 and h[0][8]==0 and h[0][9]==h[1][8] and h[1][9]==7,"same native harvested UID and mass")
        bridge=[r for r in rows[1][2] if r[2]==20 and r[4]==409]
        require(len(bridge)==1 and bridge[0][3]==4 and bridge[0][8:10]==(1,0),"guarded bridge retirement")
        require(sorted(r[3] for _,_,rr in rows[2:4] for r in rr if r[2]==6)==[3,4],"two native production recipes")
        before=epoch_rows(b);after=epoch_rows(c)
        for key,state in (((1,HUB_BASE+409),1),((3,1),9),((4,access_key(1)),1),((8,access_key(1)),1)):
            require(before[key][2][9]==state and after[key][2][9]!=state and after[key][0]==before[key][0]+1,"reservation lifetime release")
        require([t[0] for t in transfers]==[37,38],"atomic connected arrival and cancellation")
        rows=[];proof(z,rows)
        mass=[r for op,w,rr in rows if w==7 for r in rr if r[2]==10]
        output=[r for op,w,rr in rows if w==7 for r in rr if r[2]==6]
        require(len(mass)==len(output)==1 and mass[0][5]==1 and mass[0][8]==7 and mass[0][14]==output[0][5] and output[0][3]==3 and mass[0][0]>h[-1][0],"subsequent native product lineage")
        print("FE-052 independent integrated harvest, bridge, reservation, escrow and product chronology PASS")
        return
    if prefix.endswith("fe051-chain"):
        g=Path(prefix+"-genesis.fpa").read_bytes();a=Path(prefix+"-base.fpa").read_bytes();b=Path(prefix+"-final.fpa").read_bytes()
        verify(None,Path(prefix+"-genesis.fep").read_bytes(),g,None,digest(g))
        verify(g,Path(prefix+"-base.fpt").read_bytes(),a,digest(g),digest(a))
        p=Path(prefix+"-final.fpt").read_bytes();verify(a,p,b,digest(a),digest(b))
        rows=[];proof(p,rows)
        harvest=[r for op,w,rr in rows for r in rr if r[2]==11]
        mass=[r for op,w,rr in rows for r in rr if r[2]==10]
        require(len(harvest)==2 and harvest[0][8]==0 and harvest[0][9]==harvest[1][8] and harvest[1][9]==7 and harvest[0][5]==harvest[1][5],"complete same-UID native geological harvest chain")
        require({r[4] for r in harvest}=={1143,1145},"distinct native rock sites")
        require(len(mass)==1 and mass[0][5]==harvest[0][5] and mass[0][8]==7 and mass[0][0]>harvest[-1][0],"harvested UID consumed at later tick")
        outputs=[r for op,w,rr in rows for r in rr if r[2]==6]
        require(len(outputs)==1 and outputs[0][3]==3 and outputs[0][5]==mass[0][14],"manufactured output identity")
        print("FE-051 independent native harvest-to-product chronological lineage PASS")
        return
    if prefix.endswith("fe051-readmission"):
        a=Path(prefix+"-base.fpa").read_bytes();b=Path(prefix+"-final.fpa").read_bytes();p=Path(prefix+"-final.fpt").read_bytes()
        verify(a,p,b,digest(a),digest(b))
        rows=[];proof(p,rows)
        mutations=[r for op,w,rr in rows if op==48 for r in rr if r[2]==20 and r[4]==409]
        require(len(mutations)==2 and mutations[0][3]==4 and mutations[0][8:10]==(1,0) and mutations[1][3]==8 and mutations[1][8:10]==(0,1) and mutations[0][0]<mutations[1][0],"same ledge retirement and readmission")
        require(any(op==45 for op,_,_ in rows),"ordinary environmental drainage")
        before=epoch_rows(a)[(1,HUB_BASE+409)];after=epoch_rows(b)[(1,HUB_BASE+409)]
        require(after[0]==before[0]+2 and after[2][9]==1,"same ledge epoch continuity")
        print("FE-051 independent same-ledge lifetime and native readmission PASS")
        return
    if prefix.endswith(("fe050-geology","fe052-coal")):
        g=Path(prefix+"-genesis.fpa").read_bytes();a=Path(prefix+"-base.fpa").read_bytes();b=Path(prefix+"-final.fpa").read_bytes()
        verify(None,Path(prefix+"-genesis.fep").read_bytes(),g,None,digest(g))
        verify(g,Path(prefix+"-base.fpt").read_bytes(),a,digest(g),digest(a))
        p=Path(prefix+"-final.fpt").read_bytes();verify(a,p,b,digest(a),digest(b))
        rows=[];proof(p,rows)
        require(len(rows)==1 and rows[0][0]==40,"single native completion tick")
        rr=rows[0][2];completed=[r for r in rr if r[2]==6];mass=[r for r in rr if r[2]==10]
        require(sorted(r[3] for r in completed)==[3,4] and len({r[0] for r in completed})==1,"same-world simultaneous recipes")
        require(len(mass)==1 and mass[0][8]==7 and any(r[3]==3 and r[5]==mass[0][14] for r in completed),"basalt consumed by exact manufactured output")
        consumed=[r[5] for r in rr if r[2]==7]
        require(sorted(consumed)==[1,2,3],"exclusive coal and stone custody")
        print("FE-050 independent simultaneous production, exclusive inputs and geological output lineage PASS")
        return
    if prefix.endswith("fe049-autonomous"):
        a=Path(prefix+"-base.fpa").read_bytes();b=Path(prefix+"-active.fpa").read_bytes();c=Path(prefix+"-final.fpa").read_bytes()
        p=Path(prefix+"-active.fpt").read_bytes();q=Path(prefix+"-final.fpt").read_bytes()
        verify(a,p,b,digest(a),digest(b));verify(b,q,c,digest(b),digest(c))
        rows=[];proof(p,rows)
        admissions=[(w,r,rr[i+1]) for op,w,rr in rows if op==48 for i,r in enumerate(rr[:-1]) if r[2]==20 and r[3]==8 and r[9]==1 and rr[i+1][2]==12 and rr[i+1][4]==r[4] and rr[i+1][8:10]==(0,1)]
        require(admissions,"autonomous native admission")
        w,r,kit=admissions[-1];hub=(w,HUB_BASE+r[4]);before=epoch_rows(b);after=epoch_rows(c)
        transfers=[];rows=[];proof(q,rows,transfers=transfers)
        require([op for op,_,_ in rows]==[48,40,40,45,45,37,38],"connected batch chronology")
        rr=rows[0][2];retire=next((i for i,r in enumerate(rr) if r[2]==20 and r[3]==4 and r[4]==hub[1]-HUB_BASE and r[9]==0),-1)
        require(retire>0 and any(r[2]==12 and r[4:6]==kit[4:6] and r[8]==1 and r[9]==0 for r in rr[:retire]),"fluid retirement chronology")
        require(after[hub][0]==before[hub][0]+1 and after[hub][2][9]==0,"fluid retirement epoch")
        require(sorted(r[3] for op,_,rr in rows if op==40 for r in rr if r[2]==6)==[3,4],"native multi-recipe completions")
        require([t[0] for t in transfers]==[37,38],"connected escrow settlement")
        require(any(op==45 and world==3 and any(r[2]==13 for r in rr) for op,world,rr in rows)
            and any(op==45 and world==4 and any(r[2]==15 for r in rr) for op,world,rr in rows),"connected nutrition and general access releases")
        print("FE-049 independent autonomous admission/retirement and multi-recipe connected chronology PASS")
        return
    if prefix.endswith(("fe048-water","fe048-magma")):
        a=Path(prefix+"-base.fpa").read_bytes();b=Path(prefix+"-active.fpa").read_bytes();c=Path(prefix+"-final.fpa").read_bytes()
        p=Path(prefix+"-active.fpt").read_bytes();q=Path(prefix+"-final.fpt").read_bytes()
        verify(a,p,b,digest(a),digest(b));verify(b,q,c,digest(b),digest(c))
        rows=[];proof(p,rows)
        require(len(rows)==1 and rows[0][0]==47,"fluid admission command")
        _,w,rs=rows[0];hub=(w,HUB_BASE+rs[0][4]);kit=(w,rs[1][5])
        before=epoch_rows(a);active=epoch_rows(b);after=epoch_rows(c)
        for key in (hub,kit):
            require(active[key][0]==before.get(key,(0,))[0]+1 and active[key][2][9]==1 and after[key][0]==active[key][0]+1 and after[key][2][9]==0,"fluid lifetime epochs")
        transfers=[];rows=[];proof(q,rows,transfers=transfers)
        require([t[0] for t in transfers]==[37,38] and rows[0][0]==45,"fluid interruption and connected settlements")
        actor=(4,access_key(1));meal=(3,1)
        require(active[actor][2][9]==1 and after[actor][2][9]==0 and after[actor][0]==active[actor][0]+1
            and active[meal][2][9]==9 and after[meal][2][9]!=9 and after[meal][0]==active[meal][0]+1,"connected access/nutrition releases")
        require(any(op==45 and world==4 and any(r[2]==15 for r in rr) for op,world,rr in rows)
            and any(op==45 and world==3 and any(r[2]==13 for r in rr) for op,world,rr in rows),"native multi-profile evidence")
        wrong=bytearray(p);base=struct.unpack_from("<I",p,8)[0];start=20+base+52+12
        first=bytes(wrong[start:start+60]);second=bytes(wrong[start+60:start+120])
        wrong[start:start+60]=second;wrong[start+60:start+120]=first
        struct.pack_into("<I",wrong,start+4,0);struct.pack_into("<I",wrong,start+64,1)
        struct.pack_into("<I",wrong,len(wrong)-4,zlib.crc32(wrong[:-4]))
        endpoint=bytearray(b);endpoint[64:96]=digest(wrong);struct.pack_into("<I",endpoint,len(endpoint)-4,zlib.crc32(endpoint[:-4]))
        try:verify(a,wrong,endpoint,digest(a),digest(endpoint))
        except ValueError as e:require(str(e)=="fluid admission chronology","wrong fluid rejection: "+str(e))
        else:raise AssertionError("accepted reordered fluid admission")
        wrong=bytearray(p);struct.pack_into("<i",wrong,20+base+36,0)
        struct.pack_into("<I",wrong,len(wrong)-4,zlib.crc32(wrong[:-4]))
        endpoint=bytearray(b);endpoint[64:96]=digest(wrong);struct.pack_into("<I",endpoint,len(endpoint)-4,zlib.crc32(endpoint[:-4]))
        try:verify(a,wrong,endpoint,digest(a),digest(endpoint))
        except ValueError as e:require(str(e)=="fluid admission location","wrong fluid location rejection: "+str(e))
        else:raise AssertionError("accepted wrong drained ledge")
        print("FE-048 independent fluid admission, retirement, connected settlements, three profiles and forged chronology/location rejection PASS")
        return
    if prefix.endswith("fe047-bridge"):
        a=Path(prefix+"-base.fpa").read_bytes();b=Path(prefix+"-final.fpa").read_bytes();p=Path(prefix+"-final.fpt").read_bytes()
        verify(a,p,b,digest(a),digest(b))
        before=epoch_rows(a);after=epoch_rows(b);rows=[];transfers=[]
        proof(p,rows,transfers=transfers)
        cycles=[(w,rs) for op,w,rs in rows if op==46]
        require(len(cycles)==1 and [t[0] for t in transfers]==[37],"bridge cycle and connected arrival")
        w,rs=cycles[0];hub=(w,HUB_BASE+rs[0][4]);kit=(w,rs[1][5])
        require(after[hub][0]==before.get(hub,(0,))[0]+2 and after[hub][2][9]==0,"bridge hub two epochs")
        require(after[kit][0]==before.get(kit,(0,))[0]+2 and after[kit][2][9]==0,"bridge kit two epochs")
        wrong=bytearray(p);base,_,count=struct.unpack_from("<3I",p,8);cursor=20+base
        for _ in range(count):
            op=struct.unpack_from("<I",p,cursor)[0];units=struct.unpack_from("<I",p,cursor+48)[0]
            cursor+=52+32*units;size=struct.unpack_from("<I",p,cursor)[0]
            if op==46:
                # Move kit acquisition before hub admission, retaining sequence numbers.
                start=cursor+12
                first=bytes(wrong[start:start+60]);second=bytes(wrong[start+60:start+120])
                wrong[start:start+60]=second;wrong[start+60:start+120]=first
                struct.pack_into("<I",wrong,start+4,0);struct.pack_into("<I",wrong,start+64,1)
                break
            cursor+=4+size
        else: raise AssertionError("missing cycle")
        struct.pack_into("<I",wrong,len(wrong)-4,zlib.crc32(wrong[:-4]))
        endpoint=bytearray(b);endpoint[64:96]=digest(wrong);struct.pack_into("<I",endpoint,len(endpoint)-4,zlib.crc32(endpoint[:-4]))
        try:verify(a,wrong,endpoint,digest(a),digest(endpoint))
        except ValueError as e:require(str(e)=="bridge cycle chronology","wrong bridge rejection: "+str(e))
        else:raise AssertionError("accepted reordered bridge cycle")
        print("FE-047 independent bridge hub/kit epochs, connected arrival and reordered chronology rejection PASS")
        return
    if prefix.endswith("fe046-connected"):
        a=Path(prefix+"-base.fpa").read_bytes();b=Path(prefix+"-final.fpa").read_bytes();p=Path(prefix+"-final.fpt").read_bytes()
        verify(a,p,b,digest(a),digest(b))
        before=epoch_rows(a);after=epoch_rows(b);actor=(1,access_key(1));meal=(3,1)
        require(before[actor][2][9]==1 and after[actor][2][9]==0 and after[actor][0]==before[actor][0]+1,"connected access release")
        require(before[meal][2][9]==9 and after[meal][2][9]!=9 and after[meal][0]==before[meal][0]+1,"connected nutrition release")
        rows=[];transfers=[];proof(p,rows,transfers=transfers)
        require([t[0] for t in transfers]==[37,38],"arrival and cancellation")
        require(any(op==45 and w==1 and any(r[2]==15 for r in rs) for op,w,rs in rows) and any(op==45 and w==3 and any(r[2]==13 for r in rs) for op,w,rs in rows),"native multi-profile chronology")
        site=12+16*(10+16*4);key=(1,HUB_BASE+site)
        require(key not in before and after[key][0]==2 and after[key][2][9]==0,"zero-net guarded hub lifetime")
        print("FE-046 independent multi-profile epochs, bidirectional guarded hub and connected settlement PASS")
        return
    if prefix.endswith("fe045-access"):
        a=Path(prefix+"-base.fpa").read_bytes();b=Path(prefix+"-final.fpa").read_bytes();p=Path(prefix+"-final.fpt").read_bytes()
        verify(a,p,b,digest(a),digest(b))
        before=epoch_rows(a);after=epoch_rows(b);actor=(1,access_key(1))
        require(before[actor][2][9]==1 and after[actor][2][9]==0 and after[actor][0]==before[actor][0]+1,"causal access release epoch")
        require((1,ENV_CAUSAL) in after,"causal environmental marker")
        rows=[];transfers=[];proof(p,rows,transfers=transfers)
        require([t[0] for t in transfers]==[37] and any(op==45 and any(r[2]==15 and r[8:10]==(1,0) for r in rs) for op,_,rs in rows),"causal release and escrow arrival")
        wrong=bytearray(p);base,_,count=struct.unpack_from("<3I",p,8);cursor=20+base;found=0
        for _ in range(count):
            op=struct.unpack_from("<I",p,cursor)[0];units=struct.unpack_from("<I",p,cursor+48)[0]
            if op==45:
                found+=1
                if found==2:
                    struct.pack_into("<I",wrong,cursor,44);break
            cursor+=52+32*units;size=struct.unpack_from("<I",p,cursor)[0];cursor+=4+size
        require(found==2,"missing second causal environmental operation")
        struct.pack_into("<I",wrong,len(wrong)-4,zlib.crc32(wrong[:-4]))
        endpoint=bytearray(b);endpoint[64:96]=digest(wrong);struct.pack_into("<I",endpoint,len(endpoint)-4,zlib.crc32(endpoint[:-4]))
        try:verify(a,wrong,endpoint,digest(a),digest(endpoint))
        except ValueError as e:require(str(e)=="mandatory environmental causality downgrade","wrong causal downgrade rejection: "+str(e))
        else:raise AssertionError("accepted causal environmental downgrade")
        print("FE-045 independent native causal access, escrow arrival and downgrade rejection PASS")
        return
    if prefix.endswith("fe044-access"):
        a=Path(prefix+"-base.fpa").read_bytes();b=Path(prefix+"-final.fpa").read_bytes();p=Path(prefix+"-final.fpt").read_bytes()
        verify(a,p,b,digest(a),digest(b))
        before=epoch_rows(a);after=epoch_rows(b);actor=(1,access_key(1))
        require(before[actor][2][9]==1 and after[actor][2][9]==0 and after[actor][0]==before[actor][0]+1,"environment access release epoch")
        require((1,ENV_ORDER) in after,"environment order authority")
        transfers=[];rows=[];proof(p,rows,transfers=transfers)
        require([t[0] for t in transfers]==[37] and any(op==44 and any(r[2]==15 and r[8:10]==(1,0) for r in rs) for op,_,rs in rows),"connected escrow environmental release")
        print("FE-044 independent live actor release and connected arrival PASS")
        return
    if prefix.endswith("fe044-environment"):
        a=Path(prefix+"-base.fpa").read_bytes();b=Path(prefix+"-final.fpa").read_bytes();p=Path(prefix+"-final.fpt").read_bytes()
        verify(a,p,b,digest(a),digest(b))
        rows=[];proof(p,rows)
        require(len(rows)==6 and all(op==44 for op,_,_ in rows),"environment dialect")
        require({k:v for k,v in epoch_rows(b).items() if k[1]!=ENV_ORDER}==epoch_rows(a) and (1,ENV_ORDER) in epoch_rows(b),"environment hub and unrelated actor epoch continuity")
        wrong=bytearray(p);base,_,count=struct.unpack_from("<3I",p,8);cursor=20+base
        for j in range(count):
            op=struct.unpack_from("<I",p,cursor)[0];units=struct.unpack_from("<I",p,cursor+48)[0]
            if j==1:
                require(op==44,"missing ordered environment operation");struct.pack_into("<I",wrong,cursor,31);break
            cursor+=52+32*units;size=struct.unpack_from("<I",p,cursor)[0];cursor+=4+size
        struct.pack_into("<I",wrong,len(wrong)-4,zlib.crc32(wrong[:-4]))
        endpoint=bytearray(b);endpoint[64:96]=digest(wrong);struct.pack_into("<I",endpoint,len(endpoint)-4,zlib.crc32(endpoint[:-4]))
        try:verify(a,wrong,endpoint,digest(a),digest(endpoint))
        except ValueError as e:require(str(e)=="mandatory environmental order downgrade","wrong environmental downgrade rejection")
        else:raise AssertionError("accepted environmental order downgrade")
        # A fictitious zero-net admission/removal cannot disappear from the
        # persistent epoch inventory. Rehash proof and endpoint framing.
        base=struct.unpack_from("<I",p,8)[0];cursor=20+base
        require(struct.unpack_from("<I",p,cursor)[0]==44 and struct.unpack_from("<I",p,cursor+52)[0]==8,"empty native environment fixture")
        site=0;tick=0
        plus=struct.pack("<2I13i",tick,0,20,1,site,site+1,0,0,0,1,0,0,-1,-1,0)
        minus=struct.pack("<2I13i",tick,1,20,1,site,site+1,0,0,1,0,0,0,-1,-1,0)
        wrong=bytearray(p[:cursor+52]+struct.pack("<III",128,2,0)+plus+minus+p[cursor+64:])
        struct.pack_into("<I",wrong,len(wrong)-4,zlib.crc32(wrong[:-4]))
        endpoint=bytearray(b);endpoint[64:96]=digest(wrong)
        struct.pack_into("<I",endpoint,len(endpoint)-4,zlib.crc32(endpoint[:-4]))
        try:verify(a,wrong,endpoint,digest(a),digest(endpoint))
        except ValueError as e:require(str(e)=="reservation epoch continuity","wrong ephemeral hub forgery rejection")
        else:raise AssertionError("accepted unrecorded ephemeral hub lifetime")
        print("FE-044 independent environmental mutation grammar, epochs, downgrade and hidden lifetime forgery PASS")
        return
    if prefix.endswith("fe043-access"):
        a=Path(prefix+"-base.fpa").read_bytes();b=Path(prefix+"-final.fpa").read_bytes();p=Path(prefix+"-final.fpt").read_bytes()
        verify(a,p,b,digest(a),digest(b))
        before=epoch_rows(a);after=epoch_rows(b)
        require(before[(1,access_key(1))]==after[(1,access_key(1))] and before[(1,access_key(1))][2][9]==1,"live access custody continuity")
        transfers=[];proof(p,transfers=transfers);require([t[0] for t in transfers]==[36,37],"connected live access custody")
        print("FE-043 independent live access and connected transfer PASS")
        return
    if prefix.endswith("fe041-access"):
        a=Path(prefix+"-base.fpa").read_bytes();b=Path(prefix+"-edited.fpa").read_bytes();c=Path(prefix+"-final.fpa").read_bytes()
        verify(a,Path(prefix+"-edited.fpt").read_bytes(),b,digest(a),digest(b))
        verify(b,Path(prefix+"-final.fpt").read_bytes(),c,digest(b),digest(c))
        require(epoch_rows(a)==epoch_rows(b)==epoch_rows(c),"unrelated actor epoch continuity")
        print("FE-041 independent live actor epoch and affected-site membership PASS")
        return
    a=Path(prefix+"-genesis.fpa").read_bytes()
    x=Path(prefix+"-genesis.fep").read_bytes()
    b=Path(prefix+"-next.fpa").read_bytes()
    y=Path(prefix+"-next.fpt").read_bytes()
    first, head=digest(a),digest(b)
    verify(None,x,a,None,first)
    verify(a,y,b,first,head,exact_hub_membership=prefix.endswith("fe037-mixed"))
    if prefix.endswith("fe043-hubs"):
        c=Path(prefix+"-final.fpa").read_bytes();z=Path(prefix+"-final.fpt").read_bytes()
        d=Path(prefix+"-export.fpa").read_bytes();q=Path(prefix+"-export.fpt").read_bytes()
        verify(b,z,c,digest(b),digest(c));verify(c,q,d,digest(c),digest(d))
        epochs=epoch_rows(d);site=12+20*(10+16*4)
        require(epochs[(1,LIFETIME)][0]==1 and epochs[(1,HUB_BASE+site)][0]==4 and epochs[(1,HUB_BASE+site)][2][9]==0,"persistent ABA tombstone")
        require(any(w==1 and hub_epoch_key(k) and e[0]==2 and e[2][9]==0 for (w,k),e in epochs.items()),"native relocation tombstone")
        wrong=bytearray(q);base,_,count=struct.unpack_from("<3I",q,8);cursor=20+base
        for _ in range(count):
            op=struct.unpack_from("<I",q,cursor)[0];units=struct.unpack_from("<I",q,cursor+48)[0]
            if op==43:struct.pack_into("<Q",wrong,cursor+20,0);break
            cursor+=52+32*units;size=struct.unpack_from("<I",q,cursor)[0];cursor+=4+size
        else:raise AssertionError("missing hub compare-and-edit")
        struct.pack_into("<I",wrong,len(wrong)-4,zlib.crc32(wrong[:-4]))
        endpoint=bytearray(d);endpoint[64:96]=digest(wrong);struct.pack_into("<I",endpoint,len(endpoint)-4,zlib.crc32(endpoint[:-4]))
        try:verify(c,wrong,endpoint,digest(c),digest(endpoint))
        except ValueError as e:require(str(e)=="stale hub epoch","wrong stale epoch rejection")
        else:raise AssertionError("accepted stale hub edit")
        print("FE-043 independent native relocation, ABA tombstone and stale epoch forgery PASS")
        return
    if prefix.endswith("fe042-ordered"):
        c=Path(prefix+"-final.fpa").read_bytes();z=Path(prefix+"-final.fpt").read_bytes()
        verify(b,z,c,head,digest(c))
        records=[];proof(y,records)
        trace=next(rows for op,w,rows in records if op==39 and w==1)
        require(any(r[2]==20 and any(q[2] not in (8,16,20) for q in trace[j+1:]) for j,r in enumerate(trace)),"missing cross-phase native interleaving")
        require((1,-(1<<29)+2) in epoch_rows(b) and (1,-(1<<29)+2) in epoch_rows(c),"ordered marker continuity")
        print("FE-042 independent cross-phase topology ordering and persistent marker PASS")
        return
    if prefix.endswith(("fe041-custody","fe042-custody")):
        c=Path(prefix+"-final.fpa").read_bytes();z=Path(prefix+"-final.fpt").read_bytes()
        d=Path(prefix+"-export.fpa").read_bytes();q=Path(prefix+"-export.fpt").read_bytes()
        verify(b,z,c,digest(b),digest(c));verify(c,q,d,digest(c),digest(d))
        records=[];transfers=[];proof(q,records,transfers=transfers)
        require([t[0] for t in transfers]==[37,38],"arrival and cancellation coverage")
        # A forged destination has valid framing and recomputed proof/head hashes,
        # but fails explicit endpoint reconciliation.
        wrong=bytearray(q);base,_,count=struct.unpack_from("<3I",q,8);cursor=20+base
        for _ in range(count):
            op=struct.unpack_from("<I",q,cursor)[0];units=struct.unpack_from("<I",q,cursor+48)[0]
            if op==37: struct.pack_into("<Q",wrong,cursor+28,3);break
            cursor+=52+32*units;size=struct.unpack_from("<I",q,cursor)[0];cursor+=4+size
        struct.pack_into("<I",wrong,len(wrong)-4,zlib.crc32(wrong[:-4]))
        endpoint=bytearray(d);endpoint[64:96]=digest(wrong);struct.pack_into("<I",endpoint,len(endpoint)-4,zlib.crc32(endpoint[:-4]))
        try:verify(c,wrong,endpoint,digest(c),digest(endpoint))
        except ValueError:pass
        else:raise AssertionError("accepted false custody destination")
        if prefix.endswith("fe042-custody"):
            require(all((w,-(1<<29)+3) in epoch_rows(d) for w in (1,2)),"connected marker continuity")
            mixed=[];legacy_depart=[];proof(z,mixed,legacy=legacy_depart)
            legacy_arrive=[];proof(q,legacy=legacy_arrive)
            require(len(legacy_depart)==len(legacy_arrive)==1 and legacy_depart[0][0]==3 and legacy_arrive[0][0]==4,"mixed legacy transfer coverage")
            wrong_hub=bytearray(z);base,_,count=struct.unpack_from("<3I",z,8);cursor=20+base;found=False
            for _ in range(count):
                op=struct.unpack_from("<I",z,cursor)[0];units=struct.unpack_from("<I",z,cursor+48)[0]
                if op==35: struct.pack_into("<i",wrong_hub,cursor+36,7);found=True;break
                cursor+=52+32*units;size=struct.unpack_from("<I",z,cursor)[0];cursor+=4+size
            require(found,"missing mixed hub edit")
            struct.pack_into("<I",wrong_hub,len(wrong_hub)-4,zlib.crc32(wrong_hub[:-4]))
            endpoint=bytearray(c);endpoint[64:96]=digest(wrong_hub);struct.pack_into("<I",endpoint,len(endpoint)-4,zlib.crc32(endpoint[:-4]))
            try:verify(b,wrong_hub,endpoint,digest(b),digest(endpoint))
            except ValueError as exc:require(str(exc)=="native hub endpoint delta","unexpected mixed membership rejection")
            else:raise AssertionError("accepted forged hub in unrelated certified world")

            wrong=bytearray(z);base,_,count=struct.unpack_from("<3I",z,8);cursor=20+base;found=False
            for _ in range(count):
                op=struct.unpack_from("<I",z,cursor)[0];units=struct.unpack_from("<I",z,cursor+48)[0]
                if op==36: struct.pack_into("<I",wrong,cursor,3);found=True;break
                cursor+=52+32*units;size=struct.unpack_from("<I",z,cursor)[0];cursor+=4+size
            require(found,"missing connected departure")
            struct.pack_into("<I",wrong,len(wrong)-4,zlib.crc32(wrong[:-4]))
            endpoint=bytearray(c);endpoint[64:96]=digest(wrong);struct.pack_into("<I",endpoint,len(endpoint)-4,zlib.crc32(endpoint[:-4]))
            try:verify(b,wrong,endpoint,digest(b),digest(endpoint))
            except ValueError as exc:require(str(exc)=="mandatory connected custody downgrade","unexpected downgrade rejection")
            else:raise AssertionError("accepted connected authority downgrade")
            print("FE-042 connected persistent marker and legacy downgrade forgery PASS")
        print("FE-041 independent two-world membership, receipt lifecycle and destination forgery PASS")
        return
    if prefix.endswith("fe029-access"):
        records=[];proof(y,records)
        require(any(op==19 and any(row[2]==15 and row[3]==3 for row in rows) for op,_,rows in records),"missing general access release")
        require(epoch_rows(b)[(1,1)][2][2]==13,"missing nutrition release epoch")
        print("FE-029 independent access and nutrition cancellation PASS")
    if prefix.endswith("fe040-production"):
        records=[];proof(y,records)
        require(any(op==34 and any(r[2]==6 for r in rows) for op,_,rows in records),"combined production completion")
        require(sum(op==32 for op,_,_ in records)==3 and sum(op in (29,33,34) for op,_,_ in records)==29,"combined production chronology")
        require((1,-(1<<29)+1) in epoch_rows(b),"combined production mutation marker")
        print("FE-040 independent combined production/quiet removal PASS")
    if prefix.endswith("fe040-merge"):
        records=[];proof(y,records)
        merges=[r for op,w,rows in records if op==33 for r in rows if r[2]==9]
        require(len(merges)==1 and merges[0][8:10]==(2,3) and merges[0][12]==2,"combined geological merge")
        require(sum(op==32 for op,_,_ in records)==2 and (1,-(1<<29)+1) in epoch_rows(b),"combined edit/merge authority")
        print("FE-040 independent combined geological merge and quiet hub edits PASS")
    if prefix.endswith("fe040-mutation"):
        records=[];proof(y,records)
        mutations=[r for op,w,rows in records if op==33 and w==1 for r in rows if r[2]==20]
        require(len(mutations)==2 and all(r[3]==6 for r in mutations) and mutations[0][4]>mutations[1][4] and mutations[0][8:10]==(1,0) and mutations[1][8:10]==(0,1),"native mutation order")
        require(any(op==16 and w==2 for op,w,_ in records) and any(op==32 and w==1 for op,w,_ in records),"multi-world mixed coverage")
        # A correct CRC/digest is insufficient to replace the member of a
        # covered world, even when another world executes a legacy command.
        wrong=bytearray(y);base,_,commands=struct.unpack_from("<3I",y,8);cursor=20+base;found=False
        for _ in range(commands):
            op=struct.unpack_from("<I",y,cursor)[0];units=struct.unpack_from("<I",y,cursor+48)[0];cursor+=52+32*units
            size=struct.unpack_from("<I",y,cursor)[0];cursor+=4
            if op==33:
                count=struct.unpack_from("<I",y,cursor)[0]
                for k in range(count):
                    at=cursor+8+60*k;r=struct.unpack_from("<2I13i",y,at)
                    if r[2]==20 and r[9]==1:struct.pack_into("<2i",wrong,at+16,r[4]-1,r[5]-1);found=True
            cursor+=size
        require(found,"mutation membership forgery fixture")
        struct.pack_into("<I",wrong,len(wrong)-4,zlib.crc32(wrong[:-4]))
        endpoint=bytearray(b);endpoint[64:96]=digest(wrong);struct.pack_into("<I",endpoint,len(endpoint)-4,zlib.crc32(endpoint[:-4]))
        try: verify(a,wrong,endpoint,first,digest(endpoint))
        except ValueError as e: require(str(e) in ("native hub endpoint delta","native hub edit predecessor"),"wrong mutation membership rejection")
        else: raise AssertionError("accepted false mutation membership")
        print("FE-040 independent multi-world mutation membership and forgery PASS")
    if prefix.endswith("fe038-production"):
        records=[];edits=[];proof(y,records,edits)
        require(sum(op==27 for op,_,_ in records)==29 and sum(op==28 for op,_,_ in records)==2,"topology production coverage")
        require(sum(op==26 for op,_,_ in records)==5 and any(r[2]==6 for op,_,rows in records if op==27 for r in rows),"mixed topology production")
        require(not any(r[2]==18 for _,_,rows in records for r in rows),"unexpected native topology delta")
        print("FE-038 independent topology-aware production and commanded membership PASS")
    if prefix.endswith("fe038-topology"):
        records=[];edits=[];proof(y,records,edits)
        topology=[r for op,world,rows in records if op in (27,28) for r in rows if r[2]==18]
        require(len(topology)==2 and {r[8:10] for r in topology}=={(0,1),(1,0)},"native staging relocation")
        require(any(op==28 for op,_,_ in records) and any(op==26 for op,_,_ in records),"mixed topology coverage")
        # Forge the addition to a different in-bounds site while preserving
        # grammar, command shape, counters, CRCs and proof digest.
        forged=bytearray(y);base,_,commands=struct.unpack_from("<3I",y,8);cursor=20+base;found=False
        for _ in range(commands):
            op=struct.unpack_from("<I",y,cursor)[0];units=struct.unpack_from("<I",y,cursor+48)[0];cursor+=52+32*units
            size=struct.unpack_from("<I",y,cursor)[0];cursor+=4
            if op==27:
                count=struct.unpack_from("<I",y,cursor)[0]
                for k in range(count):
                    at=cursor+8+60*k;r=struct.unpack_from("<2I13i",y,at)
                    if r[2]==18 and r[9]==1:
                        struct.pack_into("<2i",forged,at+16,r[4]-1,r[5]-1);found=True
            cursor+=size
        require(found,"topology forgery fixture")
        struct.pack_into("<I",forged,len(y)-4,zlib.crc32(forged[:-4]))
        bad=bytearray(b);bad[64:96]=digest(forged);struct.pack_into("<I",bad,len(b)-4,zlib.crc32(bad[:-4]))
        try: verify(a,forged,bad,first,digest(bad))
        except ValueError as e: require(str(e) in ("native hub endpoint delta","native hub edit predecessor"),"wrong topology forgery rejection")
        else: raise AssertionError("accepted forged native topology")
        print("FE-038 independent mixed native hub topology and rehashed relocation forgery PASS")
    if prefix.endswith("fe037-ephemeral"):
        records=[];proof(y,records)
        rows=next(rows for op,_,rows in records if op==25)
        access=[r for r in rows if r[2]==15 and r[5]==1]
        require(len(access)>=2 and not access[0][8] and access[0][9] and access[-1][8] and not access[-1][9],"ephemeral native lifetime")
        require(not any(r[2]==16 and r[5]==1 for r in rows),"ephemeral terminal path")
        require(epoch_rows(b)[(1,access_key(1))][0]==len(access),"ephemeral epoch continuity")
        for cut in (next(i for i,r in enumerate(rows) if r[2]==17),max(i for i,r in enumerate(rows) if r[2]==15 and r[5]==1)):
            try: path_groups(rows[:cut]+rows[cut+1:],False,True)
            except ValueError: pass
            else: raise AssertionError("accepted incomplete ephemeral lifetime")
        print("FE-037 independent ephemeral native lifetime and missing witness/release rejection PASS")
    if prefix.endswith("fe037-mixed"):
        records=[];edits=[];offsets=[];proof(y,records,edits,offsets)
        require(len(edits)==5 and [op for op,_,_ in records].count(16)>0 and any(op==9 for op,_,_ in records),"mixed hub command coverage")
        require(any(r[2]==6 for op,_,rows in records if op==16 for r in rows),"missing native production")
        hub_edits(a,b,edits)
        # Reverse the first two operations on the same hub. Endpoint set
        # alone is unchanged, but removal now lacks a predecessor.
        forged=bytearray(y);i,j=offsets[0],offsets[3]
        require(edits[0][0]==edits[3][0] and edits[0][2]==edits[3][2],"paired hub lifetime")
        struct.pack_into("<Q",forged,i+12,2);struct.pack_into("<Q",forged,j+12,1)
        struct.pack_into("<I",forged,len(forged)-4,zlib.crc32(forged[:-4]))
        checkpoint_forged=bytearray(b);checkpoint_forged[64:96]=digest(forged)
        struct.pack_into("<I",checkpoint_forged,len(b)-4,zlib.crc32(checkpoint_forged[:-4]))
        try: verify(a,forged,checkpoint_forged,first,digest(checkpoint_forged),exact_hub_membership=True)
        except ValueError as e: require(str(e)=="native hub edit predecessor","wrong mixed hub rejection")
        else: raise AssertionError("accepted invalid mixed hub chronology")
        print("FE-037 independent ordered mixed hub membership and predecessor rejection PASS")
    if prefix.endswith("fe036-readmission"):
        records=[];proof(y,records)
        replacements=[]
        for op,world,rows in records:
            for i,r in enumerate(rows):
                if r[2]!=15 or not r[8] or r[9]: continue
                replacements.extend((r,q) for q in rows[i+1:] if q[2]==15 and q[5]==r[5] and not q[8] and q[9] and q[11]!=r[10])
        require(replacements,"native same-tick replacement")
        print("FE-036 independent native replacement PASS")
    if prefix.endswith("fe036-hubs"):
        c=Path(prefix+"-final.fpa").read_bytes();z=Path(prefix+"-final.fpt").read_bytes()
        d=Path(prefix+"-export.fpa").read_bytes();q=Path(prefix+"-export.fpt").read_bytes()
        verify(b,z,c,head,digest(c));verify(c,q,d,digest(c),digest(d))
        edits=[];proof(z,hub_out=edits);proof(q,hub_out=edits)
        require(len(edits)==2 and edits[0][1]==1 and edits[1][1]==2,"rectangular hub edit coverage")
        require(native_hub_state(b,edits[0][0])[0]==(20,16,8),"rectangular native configuration")
        hub_delta(b,c,*edits[0]);hub_delta(c,d,*edits[1])
        try: hub_delta(b,c,edits[0][0],2,edits[0][2])
        except ValueError: pass
        else: raise AssertionError("accepted reversed rectangular hub edit")
        print("FE-036 independent rectangular hub membership PASS")
    last=Path(prefix+"-final.fpa")
    if last.exists():
        c=last.read_bytes();z=Path(prefix+"-final.fpt").read_bytes()
        verify(b,z,c,head,digest(c))
        print("FE-017 independent structural epoch and production ancestry PASS segments=3")
        if prefix.endswith("fe040-mutation"):
            markers=((1,-(1<<31)),(1,-(1<<29)),(1,-(1<<29)+1))
            require(all(k not in epoch_rows(a) and epoch_rows(b)[k]==epoch_rows(c)[k]==(1,0,(0,)*15) for k in markers),"persistent mutation authority")
            records=[];proof(z,records)
            require({op for op,w,_ in records if w==1}=={31,32,34},"post-seal mutation commands")
            forged=bytearray(c);size,count=struct.unpack_from("<II",c,96);start=104+size
            offset=next(start+i*81 for i in range(count) if struct.unpack_from("<Qi",c,start+i*81)==markers[2])
            del forged[offset:offset+81];struct.pack_into("<I",forged,100,count-1)
            struct.pack_into("<I",forged,len(forged)-4,zlib.crc32(forged[:-4]))
            try: verify(b,z,forged,head,digest(forged))
            except ValueError as e: require(str(e)=="reservation epoch continuity","mutation marker removal rejection")
            else: raise AssertionError("accepted removed mutation marker")
            print("FE-040 independent persistent mutation marker and downgrade boundary PASS")
        if prefix.endswith(("fe039-phase","fe039-access")):
            markers=((1,-(1<<31)),(1,-(1<<29)))
            require(all(k not in epoch_rows(a) and epoch_rows(b)[k]==epoch_rows(c)[k]==(1,0,(0,)*15) for k in markers),"persistent combined authority")
            zrecords=[];proof(z,zrecords)
            require(any(op==30 for op,_,_ in zrecords) and any(op==31 for op,_,_ in zrecords),"combined post-seal commands")
            if prefix.endswith("fe039-access"):
                initial=epoch_rows(b)[(1,access_key(1))];final=epoch_rows(c)[(1,access_key(1))]
                require(initial[2][9]==0 and final[2][9]==1 and final[0]>initial[0],"combined ephemeral re-admission")
            else:
                records=[];proof(y,records)
                phases=[row for op,_,rows in records if op==29 for row in rows if row[2]==19]
                require(len(phases)==2 and all(r[3]==6 for r in phases) and {r[8:10] for r in phases}=={(0,1),(1,0)},"native phase 6 relocation")
                # Rehash an in-range but false member location, retaining phase grammar.
                wrong=bytearray(y);base,_,commands=struct.unpack_from("<3I",y,8);cursor=20+base;found=False
                for _ in range(commands):
                    op=struct.unpack_from("<I",y,cursor)[0];units=struct.unpack_from("<I",y,cursor+48)[0];cursor+=52+32*units
                    size=struct.unpack_from("<I",y,cursor)[0];cursor+=4
                    if op==29:
                        count=struct.unpack_from("<I",y,cursor)[0]
                        for k in range(count):
                            at=cursor+8+60*k;r=struct.unpack_from("<2I13i",y,at)
                            if r[2]==19 and r[9]==1:struct.pack_into("<2i",wrong,at+16,r[4]-1,r[5]-1);found=True
                    cursor+=size
                require(found,"phase relocation forgery fixture")
                struct.pack_into("<I",wrong,len(wrong)-4,zlib.crc32(wrong[:-4]))
                endpoint=bytearray(b);endpoint[64:96]=digest(wrong);struct.pack_into("<I",endpoint,len(endpoint)-4,zlib.crc32(endpoint[:-4]))
                try: verify(a,wrong,endpoint,first,digest(endpoint))
                except ValueError as e: require(str(e) in ("native hub endpoint delta","native hub edit predecessor"),"wrong phase membership rejection")
                else: raise AssertionError("accepted false phase membership")

            # Remove the zero-event topology marker, rehash checkpoint and ancestry.
            forged=bytearray(c);size,count=struct.unpack_from("<II",c,96);start=104+size
            offset=next(start+i*81 for i in range(count) if struct.unpack_from("<Qi",c,start+i*81)==markers[1])
            del forged[offset:offset+81];struct.pack_into("<I",forged,100,count-1)
            struct.pack_into("<I",forged,len(forged)-4,zlib.crc32(forged[:-4]))
            try: verify(b,z,forged,head,digest(forged))
            except ValueError as e: require(str(e)=="reservation epoch continuity","topology marker removal rejection")
            else: raise AssertionError("accepted removed topology marker")
            print("FE-039 independent persistent combined authority and marker removal forgery PASS")
        if prefix.endswith("fe038-repeat"):
            initial=epoch_rows(b)[(1,access_key(1))];final=epoch_rows(c)[(1,access_key(1))]
            require(initial[2][9]==0 and final[2][9]==1 and final[0]>initial[0],"sealed ephemeral re-admission")
            require((1,-(1<<31)) in epoch_rows(c),"persistent mandatory geometry")
            print("FE-038 independent sealed ephemeral re-admission PASS")
        if prefix.endswith(("fe032-cross","fe033-geometry")):
            records=[];proof(y,records)
            require(any(abs(a[13]-b[13])==1024 for _,_,rows in records for a,b in zip(rows,rows[1:]) if a[2]==b[2]==16 and a[5]==b[5] and a[9] and b[9]),"cross-level route edge")
            recovery=Path(prefix+"-recovery.fpa").read_bytes();recovery_proof=Path(prefix+"-recovery.fpt").read_bytes()
            verify(c,recovery_proof,recovery,digest(c),digest(recovery))
            require(epoch_rows(recovery)[(1,-1)][2][14]==1,"cross-level rescue recovery")
            records=[];proof(recovery_proof,records)
            # A live route advancing to an unrelated cell must fail even
            # when the replacement face is otherwise structurally valid.
            forged=False
            for op,world,rows in records:
                if op not in (22,24,25) or not any(r[2]==16 and r[8] and r[9] for r in rows): continue
                for i,r in enumerate(rows):
                    if r[2]==15 and r[8] and r[9] and r[12]!=r[13]:
                        altered=list(r);altered[13]+=32
                        bad=list(rows);bad[i]=tuple(altered)
                        try: path_groups(bad,False,op in (24,25))
                        except ValueError as e: require(str(e)=="path chronological suffix","wrong route advance rejection")
                        else: raise AssertionError("accepted unrelated route advance")
                        forged=True;break
                if forged: break
            require(forged,"route advance forgery fixture")
            if prefix.endswith("fe033-geometry"):
                all_records=[];proof(y,all_records);proof(recovery_proof,all_records)
                admissions=[rows for op,_,rows in all_records if op in (24,25) and any(r[2]==17 for r in rows)]
                require(admissions,"native admission path witness")
                rows=admissions[0];i=next(i for i,r in enumerate(rows) if r[2]==17)
                bad=list(rows);bad.pop(i)
                try: path_groups(bad,False,True)
                except ValueError: pass
                else: raise AssertionError("accepted missing admission cell")
                print("FE-033 independent admission path and missing-cell rejection PASS")
            print("FE-032 cross-level path and recovery PASS")
        if prefix.endswith("fe032-mass"):
            before={};after={}
            require(certified_ledger(checkpoint(b)[-1],before)=={2:0} and before[(2,3)]==3,"imported baseline mass")
            require(certified_ledger(checkpoint(c)[-1],after)=={2:2} and after[(2,3)]==2,"imported changed mass")
            records=[];proof(z,records)
            require(records[0][0]==16 and any(r[2]==9 for r in records[0][2]),"nonempty consolidation")
            print("FE-032 nonempty consolidation and changed binding mass PASS")
        if prefix.endswith(("fe031-path","fe034-mandatory")):
            old=epoch_rows(b);cancelled=epoch_rows(c);first=old[(1,access_key(1))][2][11]
            require(old[(1,path_key(1,1))][2][9]==1 and cancelled[(1,path_key(1,1))][2][9]==0,"second face epoch cancellation")
            recovery=Path(prefix+"-recovery.fpa").read_bytes();proofbytes=Path(prefix+"-recovery.fpt").read_bytes();verify(c,proofbytes,recovery,digest(c),digest(recovery))
            records=[];proof(proofbytes,records);require(any(r[2]==15 and not r[8] and r[9] and r[11]!=first for _,_,rows in records for r in rows),"worker replacement receipt")
            require(epoch_rows(recovery)[(1,-1)][2][14]==1,"direct rescue recovery")
            if prefix.endswith("fe034-mandatory"):
                marker=(1,-(1<<31))
                require(marker not in epoch_rows(a) and all(epoch_rows(cp)[marker]==(1,0,(0,)*15) for cp in (b,c,recovery)),"persistent mandatory geometry marker")
                promoted=[];proof(y,promoted)
                require(promoted[0][0]==25 and all(op==24 for op,_,_ in records),"mandatory command dialect")
                forged=bytearray(b);state_size,nrows=struct.unpack_from("<II",forged,96)
                at=104+state_size
                require(struct.unpack_from("<Qi",forged,at)==marker,"marker row first")
                del forged[at:at+81];struct.pack_into("<I",forged,100,nrows-1)
                struct.pack_into("<I",forged,len(forged)-4,zlib.crc32(forged[:-4]))
                try: verify(a,y,forged,digest(a),digest(forged))
                except ValueError as e: require(str(e)=="reservation epoch continuity","marker removal rejection")
                else: raise AssertionError("accepted removed geometry authority marker")
                print("FE-034 independently rejected rehashed mandatory marker removal")
            # Forge a non-first path cell; repair proof and archive hashes.
            bad=bytearray(z);base=struct.unpack_from("<I",z,8)[0];cursor=20+base+52+4;count=struct.unpack_from("<I",bad,cursor)[0];off=None
            for j in range(count):
                pos=cursor+8+60*j;row=struct.unpack_from("<2I13i",bad,pos)
                if row[2]==16 and row[14]==1:off=pos;break
            require(off is not None,"second face forgery fixture")
            tile=struct.unpack_from("<i",bad,off+48)[0]+32;struct.pack_into("<i",bad,off+48,tile);struct.pack_into("<i",bad,off+16,tile)
            struct.pack_into("<I",bad,len(bad)-4,zlib.crc32(bad[:-4]));forged=bytearray(c);forged[64:96]=digest(bad);struct.pack_into("<I",forged,len(forged)-4,zlib.crc32(forged[:-4]))
            try: verify(b,bad,forged,head,digest(forged))
            except ValueError as e: require(str(e)=="cross-command path predecessor","wrong second face forgery rejection")
            else: raise AssertionError("accepted forged path predecessor")
            print("FE-031 independent route cell epochs, replacement, multi-face forgery rejection PASS")
        if prefix.endswith("fe030-access") or prefix.endswith("fe030-hazard"):
            old=epoch_rows(b)[(1,access_key(1))];new=epoch_rows(c)[(1,access_key(1))]
            require(old[2][9]==1 and new[0]>old[0] and new[2][9]==0,"access epoch endpoints")
            if prefix.endswith("fe030-access"):
                require(new[2][14]==1 and epoch_rows(c)[(1,-1)][2][14]==1,"access to rescue completion")
            else:
                require(new[2][14]==0 and new[0]==old[0]+1,"hazard cancellation epoch")
                bad=bytearray(z);base=struct.unpack_from("<I",bad,8)[0];off=20+base+52+4+8
                require(struct.unpack_from("<i",bad,off+8)[0]==15,"hazard first row")
                progress=struct.unpack_from("<i",bad,off+24)[0];struct.pack_into("<i",bad,off+24,(progress+1)%10)
                struct.pack_into("<I",bad,len(bad)-4,zlib.crc32(bad[:-4]))
                forged=bytearray(c);forged[64:96]=digest(bad);struct.pack_into("<I",forged,len(forged)-4,zlib.crc32(forged[:-4]))
                try: verify(b,bad,forged,head,digest(forged))
                except ValueError as e: require(str(e)=="cross-command access predecessor","wrong access predecessor rejection")
                else: raise AssertionError("accepted forged access predecessor")
            print("FE-030 independent access epoch and transition authority PASS")
        if prefix.endswith("fe029-environment"):
            old=epoch_rows(b)[(1,-1)];new=epoch_rows(c)[(1,-1)]
            require(old[0]==1 and old[2][9]==1 and new[0]==2 and new[2][9]==0 and new[2][14]==0,"environmental rescue epoch")
            records=[];proof(z,records)
            require(any(op==19 and any(row[2]==14 for row in rows) for op,_,rows in records),"missing environmental rescue release")
            # Rehash a locally grammatical release with stale predecessor progress.
            bad=bytearray(z);base,_,commands=struct.unpack_from("<3I",bad,8);cursor=20+base;off=None
            for _ in range(commands):
                units=struct.unpack_from("<I",bad,cursor+48)[0];cursor+=52+32*units
                n=struct.unpack_from("<I",bad,cursor)[0];rowcount=struct.unpack_from("<I",bad,cursor+4)[0]
                for j in range(rowcount):
                    pos=cursor+12+60*j
                    if struct.unpack_from("<i",bad,pos+8)[0]==14: off=pos
                cursor+=4+n
            require(off is not None,"release forgery fixture")
            before=struct.unpack_from("<i",bad,off+24)[0];struct.pack_into("<i",bad,off+24,before+1)
            struct.pack_into("<I",bad,len(bad)-4,zlib.crc32(bad[:-4]))
            forged=bytearray(c);forged[64:96]=digest(bad);struct.pack_into("<I",forged,len(forged)-4,zlib.crc32(forged[:-4]))
            try: verify(b,bad,forged,head,digest(forged))
            except ValueError as e: require(str(e)=="cross-command rescue predecessor","wrong environment forgery rejection")
            else: raise AssertionError("accepted stale environmental rescue predecessor")
            print("FE-029 independent zero-tick rescue release, epoch continuity and stale predecessor rejection PASS")
        if prefix.endswith("fe028-rescue"):
            first_epochs=epoch_rows(b);final_epochs=epoch_rows(c)
            require(first_epochs[(1,-1)][0]==1 and first_epochs[(1,1)][0]==1,"disjoint item/actor epochs")
            rescue=final_epochs[(1,-1)]
            require(rescue[0]>2 and rescue[2][9]==0 and rescue[2][14]==1 and final_epochs[(1,1)][0]==1,"rescue completion")
            # Forge previous progress, preserving current endpoint and
            # rehashing the archive, to test cross-seal authority.
            forged_proof=bytearray(z);base=struct.unpack_from("<I",z,8)[0];cursor=20+base
            offset=cursor+52+4+8
            require(struct.unpack_from("<i",z,offset+8)[0]==14,"rescue first progression row")
            struct.pack_into("<i",forged_proof,offset+24,struct.unpack_from("<i",z,offset+28)[0])
            struct.pack_into("<I",forged_proof,len(z)-4,zlib.crc32(forged_proof[:-4]))
            forged=bytearray(c);forged[64:96]=digest(forged_proof)
            struct.pack_into("<I",forged,len(forged)-4,zlib.crc32(forged[:-4]))
            try: verify(b,forged_proof,forged,head,digest(forged))
            except ValueError as e: require(str(e)=="cross-command rescue predecessor","wrong rescue predecessor rejection")
            else: raise AssertionError("accepted forged rescue predecessor")
            print("FE-028 independent victim/item epoch isolation and cross-seal rescue predecessor PASS")
        if prefix.endswith("fe027-nutrition"):
            # Forge the consumer and previous worker together, keeping the
            # receipt grammar and epoch row valid. An independent predecessor
            # check must reject this even after repairing hashes.
            forged_proof=bytearray(z)
            base,_,commands=struct.unpack_from("<3I",z,8)
            cursor=20+base
            offset=None
            for _ in range(commands):
                units=struct.unpack_from("<I",z,cursor+48)[0]
                cursor+=52+32*units
                size=struct.unpack_from("<I",z,cursor)[0];cursor+=4
                count=struct.unpack_from("<I",z,cursor)[0]
                for i in range(count):
                    at=cursor+8+60*i
                    row=struct.unpack_from("<2I13i",z,at)
                    if row[2]==13 and row[9]==4: offset=at
                cursor+=size
            require(offset is not None,"nutrition consumption fixture")
            struct.pack_into("<i",forged_proof,offset+12,2)
            struct.pack_into("<i",forged_proof,offset+40,2)
            struct.pack_into("<I",forged_proof,len(z)-4,zlib.crc32(forged_proof[:-4]))
            forged=bytearray(c)
            state_size,epoch_count=struct.unpack_from("<II",forged,96)
            require(epoch_count==1,"nutrition epoch fixture")
            struct.pack_into("<i",forged,104+state_size+21+12,2)
            struct.pack_into("<i",forged,104+state_size+21+40,2)
            forged[64:96]=digest(forged_proof)
            struct.pack_into("<I",forged,len(forged)-4,zlib.crc32(forged[:-4]))
            try: verify(b,forged_proof,forged,head,digest(forged))
            except ValueError as e: require(str(e)=="cross-command custody predecessor","wrong nutrition predecessor rejection")
            else: raise AssertionError("accepted forged nutrition predecessor")
            print("FE-027 nutrition cross-seal consumer forgery rejected")
        if prefix.endswith("fe025-hazard"):
            # The linked final cancellation's old worker can be forged while
            # preserving the row grammar, epoch count, state and hashes.
            forged_proof=bytearray(z)
            base=struct.unpack_from("<I",z,8)[0]
            row_offset=20+base+52+4+8
            struct.pack_into("<i",forged_proof,row_offset+40,1)
            struct.pack_into("<I",forged_proof,len(z)-4,zlib.crc32(forged_proof[:-4]))
            forged=bytearray(c)
            state_size,epoch_count=struct.unpack_from("<II",forged,96)
            require(epoch_count==1,"hazard epoch fixture")
            struct.pack_into("<i",forged,104+state_size+21+40,1)
            forged[64:96]=digest(forged_proof)
            struct.pack_into("<I",forged,len(forged)-4,zlib.crc32(forged[:-4]))
            try: verify(b,forged_proof,forged,head,digest(forged))
            except ValueError as e: require(str(e)=="cross-command custody predecessor","wrong predecessor rejection")
            else: raise AssertionError("accepted forged cross-command predecessor")
            print("FE-025 forged cross-seal custody predecessor rejected")
        export=Path(prefix+"-export.fpa")
        if export.exists():
            d=export.read_bytes();q=Path(prefix+"-export.fpt").read_bytes()
            verify(c,q,d,digest(c),digest(d))
            print("Independent four-segment geological authority PASS")
            if prefix.endswith("fe035-extended"):
                lifetime_verifier_regression()
                returned=Path(prefix+"-return.fpa").read_bytes();retproof=Path(prefix+"-return.fpt").read_bytes()
                verify(d,retproof,returned,digest(d),digest(returned))
                for image,front,expected in ((b,0,(3,2)),(c,1000,(5,0)),(d,9991,(5,0)),(returned,9991,(5,0))):
                    bindings={};require(certified_ledger(checkpoint(image)[-1],bindings)=={2:front} and bindings=={(2,18001):expected[0],(2,18002):expected[1]},"extended binding frontier")
                commands=[];proof(z,commands);require(any(r[2]==9 and r[5]==18002 and r[14]==18001 and r[8:10]==(2,3) and r[12]==2 for _,_,rows in commands for r in rows),"imported bidirectional merge")
                hubs=[];proof(y,hub_out=hubs);proof(retproof,hub_out=hubs)
                require(hubs==[(2,1,(11,10,4)),(2,2,(11,10,4))],"extended hub lifecycle")
                hub_delta(a,b,*hubs[0]);hub_delta(d,returned,*hubs[1])
                require(native_hubs(b,2)==native_hubs(c,2)==native_hubs(d,2),"hub survives geological turnover")
                # Fixture-specific lifecycle oracle: reverse the hub edit
                # and recompute the proof CRC; the expected transition rejects it.
                bad=bytearray(retproof); base=struct.unpack_from("<I",bad,8)[0];cursor=20+base
                require(struct.unpack_from("<I",bad,cursor)[0]==26,"hub command first")
                struct.pack_into("<Q",bad,cursor+12,1) # removal -> designation
                struct.pack_into("<I",bad,len(bad)-4,zlib.crc32(bad[:-4]))
                forged=[];proof(bad,hub_out=forged)
                try: hub_delta(d,returned,*forged[0])
                except ValueError: pass
                else: raise AssertionError("accepted reversed hub edit")
                # Modify the post-merge receiver certificate and repair all
                # enclosing checksums/digests. The chronological merge still
                # requires 5 units and rejects the fabricated 4-unit binding.
                state=bytearray(checkpoint(c)[-1]);_,_,_,_,inner,items,receipts=struct.unpack_from("<4sHHQIII",state)
                at=28+inner+22*items+71*receipts
                nf,nc=struct.unpack_from("<II",state,at);at+=8+16*nf
                require(nc==2 and struct.unpack_from("<QII",state,at)==(2,18001,5),"receiver certificate fixture")
                struct.pack_into("<I",state,at+12,4)
                struct.pack_into("<I",state,len(state)-4,zlib.crc32(state[:-4]))
                forged_proof=bytearray(z);forged_proof[-4-len(state):-4]=state
                struct.pack_into("<I",forged_proof,len(forged_proof)-4,zlib.crc32(forged_proof[:-4]))
                forged_archive=bytearray(c);forged_archive[104:104+len(state)]=state;forged_archive[64:96]=digest(forged_proof)
                struct.pack_into("<I",forged_archive,len(forged_archive)-4,zlib.crc32(forged_archive[:-4]))
                try: verify(b,forged_proof,forged_archive,digest(b),digest(forged_archive))
                except ValueError as e: require(str(e)=="geological binding continuity","forged mass rejection")
                else: raise AssertionError("accepted rehashed receiver mass alteration")
                print("FE-035 independent extended bindings, 8991 post-change merges, matched hub lifecycle and returned certificates PASS")
            if prefix.endswith("fe034-binding"):
                before={};after={};exported={}
                require(certified_ledger(checkpoint(b)[-1],before)=={2:0} and before=={(2,1):3,(2,2):2},"initial imported bindings")
                require(certified_ledger(checkpoint(c)[-1],after)=={2:1} and after=={(2,1):5,(2,2):0},"bidirectional native binding changes")
                require(certified_ledger(checkpoint(d)[-1],exported)=={2:1} and exported==after,"frozen departed and retired certificates")
                commands=[];proof(z,commands);require(any(r[2]==9 and r[5]==2 and r[14]==1 and r[8:10]==(2,3) and r[12]==2 for _,_,rows in commands for r in rows),"receiver growth and donor retirement receipt")
                print("FE-034 independent native receiver growth, donor retirement and frozen re-export certificate PASS")
            if prefix.endswith("fe033-scale"):
                masses={}
                require(certified_ledger(checkpoint(b)[-1],masses)=={2:0} and masses[(2,18003)]==3,"scale mass baseline")
                midmass={};midfrontier=certified_ledger(checkpoint(c)[-1],midmass)
                require(midmass[(2,18003)]==2 and midfrontier=={2:4997},"changed mass before two full overwrites")
                first_rows=[];proof(z,first_rows)
                changes=[r for op,w,rows in first_rows if op==16 and w==2 for r in rows if r[2]==9 and r[5]==18003]
                require(len(changes)==1 and changes[0][8:10]==(3,6) and changes[0][12]==1,"donor reduction and receiver promotion")
                require(any(r[2]==9 and r[8]-r[12]==0 for _,_,rows in first_rows for r in rows),"native donor retirement")
                masses={};frontier=certified_ledger(checkpoint(d)[-1],masses)
                require(masses[(2,18003)]==2 and frontier[2]-midfrontier[2]>=8192,"changed mass across turnover")
                require(frontier=={2:13988},"two full overwrites")
                print("FE-033 changed imported mass across two native history overwrites PASS")
            if prefix.endswith("fe026-scale"):
                returned=Path(prefix+"-return.fpa").read_bytes()
                retproof=Path(prefix+"-return.fpt").read_bytes()
                verify(d,retproof,returned,digest(d),digest(returned))
                for image,expected_total in ((b,0),(c,5000),(d,9000),(returned,9000)):
                    bindings={}
                    require(certified_ledger(checkpoint(image)[-1],bindings)=={2:expected_total},"scale frontier")
                    require(bindings.get((2,11001))==3,"scale retained imported mass")
                commands=[]
                proof(z,commands);proof(q,commands)
                require(len(commands)==9,"scale command count")
                for op,world,rows in commands:
                    require(op==16 and world==2 and len(rows)==4000,"scale native rows")
                    workers=set()
                    for i in range(0,len(rows),4):
                        acquire,pickup,release,merge=rows[i:i+4]
                        require([r[2] for r in (acquire,pickup,release,merge)]==[12,12,12,9],"scale local receipt")
                        require(acquire[8:10]==(0,1) and pickup[8:10]==(1,2) and release[8:10]==(2,4),"scale custody phases")
                        require(len({r[5] for r in (acquire,pickup,release,merge)})==1 and len({r[4] for r in (acquire,pickup,release,merge)})==1,"scale UID/site")
                        require(acquire[11] not in workers,"scale one merge per worker")
                        workers.add(acquire[11])
                    require(len(workers)==1000,"scale worker coverage")
                print("FE-026 independent 9000 native merges, two full turnovers, retained binding and return PASS segments=5")
        if export.exists() and prefix.endswith("fe024-rollover"):
            # Forge only a certified frontier, preserving all framing,
            # inner/outer CRCs, proof endpoint and proof/checkpoint hashes.
            state=bytearray(checkpoint(c)[-1])
            _,_,_,_,inner,items,receipts=struct.unpack_from("<4sHHQIII",state)
            at=28+inner+22*items+71*receipts+8+8
            total=struct.unpack_from("<Q",state,at)[0]
            struct.pack_into("<Q",state,at,total+1)
            struct.pack_into("<I",state,len(state)-4,zlib.crc32(state[:-4]))
            forged_proof=bytearray(z)
            forged_proof[-4-len(state):-4]=state
            struct.pack_into("<I",forged_proof,len(z)-4,zlib.crc32(forged_proof[:-4]))
            forged=bytearray(c);forged[104:104+len(state)]=state
            forged[64:96]=digest(forged_proof)
            struct.pack_into("<I",forged,len(forged)-4,zlib.crc32(forged[:-4]))
            try: verify(b,forged_proof,forged,head,digest(forged))
            except ValueError as e: require(str(e)=="geological frontier continuity","wrong forgery rejection")
            else: raise AssertionError("accepted forged frontier")
    rejected=0
    for prev,segment,current,trust,expected in [
        (a,y,b,bytes(32),head),(a,x,b,first,head),(a,y,b[:-1],first,head),
        (a,y[:-1],b,first,head),(a,y,b,first,bytes(32))]:
        try:verify(prev,segment,current,trust,expected)
        except ValueError:rejected+=1
        else:raise AssertionError("accepted invalid chain")
    size,rows=struct.unpack_from("<II",b,96)
    if rows:
        forged=bytearray(b)
        offset=104+size+12
        epoch=struct.unpack_from("<Q",forged,offset)[0]
        struct.pack_into("<Q",forged,offset,epoch+1)
        struct.pack_into("<I",forged,len(forged)-4,zlib.crc32(forged[:-4]))
        try: verify(a,y,forged,first,digest(forged))
        except ValueError: rejected+=1
        else: raise AssertionError("accepted forged epoch")
    # A checksum-valid forged continuous transition must fail semantic
    # validation, even before checking the proof digest or native replay.
    _,_,base,_,commands=struct.unpack_from("<4s4I",y)
    cursor=20+base
    for _ in range(commands):
        op=struct.unpack_from("<I",y,cursor)[0]
        units=struct.unpack_from("<I",y,cursor+48)[0]
        cursor+=52+32*units
        size=struct.unpack_from("<I",y,cursor)[0];cursor+=4
        if op in (14,16,17,18,20,22,24,25):
            count=struct.unpack_from("<I",y,cursor)[0]
            native=[cursor+8+60*i for i in range(count) if struct.unpack_from("<i",y,cursor+8+60*i+8)[0]==12]
            if native:
                forged=bytearray(y);struct.pack_into("<i",forged,native[0]+12,1)
                struct.pack_into("<I",forged,len(forged)-4,zlib.crc32(forged[:-4]))
                try:proof(forged)
                except ValueError:rejected+=1
                else:raise AssertionError("accepted forged native custody recipe")
                break
        cursor+=size
    print(f"FE-010 independent FPA1 ancestry PASS segments=2 rejected={rejected} head={head.hex()}")

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("prefix")
    main(p.parse_args().prefix)
