"""Larger physical multi-wave construction and dependency recovery, public ABI."""
from automatic_pressure_consumer import peak_process_bytes,read_policy
from automatic_contention_consumer import *
import time

W,H,LEVELS,POPULATION=48,48,8,32
MAX_TICKS=1000
MAX_SAVE=4*1024*1024
MAX_JOURNAL=768
MAX_PROCESS_BYTES=160*1024*1024

def tile(x,y,z=4):return (z*H+y)*W+x
def xyz(t):
    z,r=divmod(t,W*H)
    y,x=divmod(r,W)
    return x,y,z

def physical(w,t):
    recipe,uid=I(),I()
    rc=provenance(w,*xyz(t),C.byref(recipe),C.byref(uid))
    return rc,recipe.value,uid.value

def admit_group(w,pid,priority,sites,deps=()):
    targets,stages,recipes=zip(*sites)
    out=U(SENTINEL)
    rc=enqueue(w,priority,arr(*targets),arr(*stages),arr(*recipes),len(sites),
               arr(*deps) if deps else None,len(deps),C.byref(out))
    assert rc==0 and out.value==pid,(pid,rc)
    n=requests(w,pid,None,0)
    assert n==len(sites)
    ids=arr(*([0]*n))
    assert requests(w,pid,ids,n)==n
    for rid,(t,s,k) in zip(ids,sorted(sites)):
        assert req(w,rid)==[rid,pid,t,s,k,priority,0]
    return list(ids)

def run(w):
    origin=snap(w)
    assert begin(w)==0
    prepare(w)
    A,B=tile(6,3),tile(6,7)
    chain=[(tile(10,3),tile(11,3),7),(tile(10,7),tile(11,7),11),(tile(14,3),tile(15,3),12)]
    specs={
        1:(255,[(A-1,A,11),(B-1,B,7)],()),
        2:(200,[(A+1,A,7),(B+1,B,11)],(1,)),
        3:(190,[chain[0]],(1,)),
        4:(190,[chain[1]],(3,)),
        5:(190,[chain[2]],(4,)),
        6:(180,[chain[0]],(1,)),
        7:(180,[chain[1]],(6,)),
        8:(180,[chain[2]],(7,)),
        9:(245,[(A+W,A,7),(B+W,B,12)],(2,)),
        10:(250,[(tile(14,7),tile(15,7),11)],(8,9)),
    }
    ids={p:admit_group(w,p,*specs[p]) for p in range(1,6)}
    assert configure(w,1,32,65536)==0 and lifecycle(w,1)==0
    assert supply(w,4,1,1,4)==0
    supplied=1
    cp=snap(w)
    cold=load(C.create_string_buffer(cp),len(cp))
    assert cold
    try:
        completed,activated,migrated={}, {}, {}
        partial_tick=root_cancel=chain_cancel=retry_tick=wave3_tick=0
        partial_uid=None
        rejected_cancel_count=0
        reloads=peak_active=peak_leases=0
        peak_save=len(cp)
        for tick in range(1,MAX_TICKS+1):
            assert step(w,1)==step(cold,1)==0
            assert audit(w)==audit(cold)==0,tick
            image=snap(w)
            assert image==snap(cold),tick
            peak_save=max(peak_save,len(image))
            states={pid:project(w,pid)[2] for pid in ids}
            assert read_policy(w)==read_policy(cold)
            peak_active=max(peak_active,sum(s==1 for s in states.values()))
            leases={}
            for pid,rr in ids.items():
                for rid in rr:
                    row=req(w,rid)
                    if row[6]==1:
                        assert row[3] not in leases and all(states[d]==2 for d in specs[pid][2]),(tick,pid,states)
                        leases[row[3]]=rid
                if states[pid] in (1,2):
                    activated.setdefault(pid,tick)
                    assert all(states[d]==2 for d in specs[pid][2])
                if states[pid]==2:
                    completed.setdefault(pid,tick)
            peak_leases=max(peak_leases,len(leases))
            actual=[(t,physical(w,t)) for t,_,_ in specs[1][1]]
            count=sum(row[0]==2 for _,row in actual)
            if not partial_tick and count==1:
                partial_tick=tick
                partial_uid=next((t,row[2]) for t,row in actual if row[0]==2)
                assert states[1]==1 and supplied==1 and all(req(w,r)[6]==1 for r in ids[1])
                for q in (w,cold):
                    assert cancel(q,3)==0
                    assert project(q,3)[2]==3
                    assert req(q,ids[3][0])[6]==3
                root_cancel=tick
            if partial_tick and tick<=partial_tick+16:
                assert count==1 and states[1]==1 and physical(w,partial_uid[0])[2]==partial_uid[1]
                assert all(req(w,r)[6]==1 for r in ids[1])
                rejected(w,'partial completion cancel',-2,lambda:cancel(w,1))
                assert cancel(cold,1)==-2 and snap(w)==snap(cold)
                rejected_cancel_count+=1
                if tick==partial_tick+16:
                    for q in (w,cold):assert supply(q,4,2,1,4)==0
                    supplied+=1
            if root_cancel and not chain_cancel:
                # Cancellation does not implicitly cascade; existing child
                # and grandchild remain blocked, even after their former
                # root's own prerequisite completes.
                assert states[4]==states[5]==0
                assert req(w,ids[4][0])[6]==req(w,ids[5][0])[6]==0
                if 1 in completed and tick>=completed[1]+16:
                    for q in (w,cold):
                        assert cancel(q,5)==0 and cancel(q,4)==0
                        for pid in (4,5):
                            assert project(q,pid)[2]==3 and req(q,ids[pid][0])[6]==3
                        for pid in (6,7,8):
                            got=admit_group(q,pid,*specs[pid])
                            if q==w:ids[pid]=got
                            else:assert ids[pid]==got
                            assert not set(got).intersection(ids[pid-3])
                        for x in range(3,8):
                            assert supply(q,4,x,1,4)==0
                    supplied+=5
                    chain_cancel=retry_tick=tick
            # Release only one of the first group's stages at first. The
            # peer group cannot acquire one member while the other is held.
            if 1 in completed and '1a' not in migrated and tick>=completed[1]+16:
                for q in (w,cold):
                    assert migrate(q,ids[1][0],A-2)==0
                    assert req(q,ids[1][0])[6]==2
                migrated['1a']=tick
            if '1a' in migrated and '1b' not in migrated:
                assert all(req(w,r)[6]==0 for r in ids[2])
                if tick>=migrated['1a']+8:
                    for q in (w,cold):assert migrate(q,ids[1][1],B-2)==0
                    migrated['1b']=tick
            # Late third-wave two-member peer arrives while second wave
            # owns both stage leases. It must not preempt them.
            if not wave3_tick and 2 in activated:
                assert all(req(w,r)[6]==1 for r in ids[2])
                for q in (w,cold):
                    for pid in (9,10):
                        got=admit_group(q,pid,*specs[pid])
                        if q==w:ids[pid]=got
                        else:assert ids[pid]==got
                wave3_tick=tick
            if wave3_tick and '2' not in migrated:
                assert all(req(w,r)[6]==0 for r in ids[9])
                if 2 in completed and tick>=completed[2]+16:
                    for q in (w,cold):
                        for rid,alt in zip(ids[2],(A+2,B+2)):
                            assert migrate(q,rid,alt)==0
                        for x in range(8,11):
                            assert supply(q,4,x,1,4)==0
                    supplied+=3
                    migrated['2']=tick
            # No ghost occupancy from cancelled chain, and build count
            # must never exceed material supplied; canceled targets count
            # only under their new project IDs.
            built=0
            for pid in ids:
                if pid in (3,4,5):continue
                for t,_,recipe in specs[pid][1]:
                    status,k,uid=physical(w,t)
                    if status==2:
                        assert k==recipe and uid>0
                        built+=1
            assert built<=supplied,(tick,built,supplied)
            image=snap(w)
            assert image==snap(cold),tick
            peak_save=max(peak_save,len(image))
            assert peak_save<=MAX_SAVE and jc(w)<=MAX_JOURNAL
            if tick%16==0:
                restored=load(C.create_string_buffer(image),len(image))
                assert restored
                destroy(cold)
                cold=restored
                assert snap(cold)==image
                reloads+=1
            if len(completed)==7 and tick>=max(completed.values())+32:
                break
        assert set(completed)=={1,2,6,7,8,9,10},(tick,completed,activated,migrated)
        assert root_cancel==partial_tick and chain_cancel>=completed[1]+16
        assert rejected_cancel_count==17 and supplied==10
        assert activated[2]>migrated['1b'] and activated[9]>migrated['2']
        assert activated[10]>=max(completed[8],completed[9])
        assert peak_active>=2 and peak_leases>=3 and reloads>=10
        assert all(project(w,p)[2]==3 for p in (3,4,5))
        kits=set()
        for pid in completed:
            for t,_,kind in specs[pid][1]:
                status,k,uid=physical(w,t)
                assert status==2 and k==kind and uid>0
                kits.add(uid)
        assert len(kits)==10 and physical(w,partial_uid[0])[2]==partial_uid[1]
        final=snap(w)
        commands=journal(w)
        q=replay(C.create_string_buffer(origin),len(origin),commands,len(commands),tick)
        assert q
        try:
            assert snap(q)==final and audit(q)==0
            peak=peak_process_bytes()
            assert 0<peak<=MAX_PROCESS_BYTES
        finally:destroy(q)
        print(f'PASS Stage582 automatic multiwave ticks={tick} population={POPULATION} completed=7 members=10 cancelled=3 partial_tick={partial_tick} partial_rejections={rejected_cancel_count} chain_cancel_tick={chain_cancel} retry_tick={retry_tick} wave3_tick={wave3_tick} migrations={migrated} completion_ticks={completed} activation_ticks={activated} reloads={reloads} peak_active={peak_active} peak_leases={peak_leases} peak_save_bytes={peak_save} save_limit={MAX_SAVE} commands={len(commands)} journal_limit={MAX_JOURNAL} peak_process_bytes={peak} process_limit={MAX_PROCESS_BYTES} dependency_recovery=PASS atomic=PASS distinct_kits=PASS exact_replay=PASS')
    finally:destroy(cold)

if __name__=='__main__':
    start=time.monotonic()
    w=create(C.byref(Config(W,H,LEVELS,POPULATION,42)))
    assert w
    try:run(w)
    finally:destroy(w)
    print(f'Multiwave elapsed seconds={time.monotonic()-start:.3f}')
