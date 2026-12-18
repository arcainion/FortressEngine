"""Physical pressure qualification through the public linked ABI only.

Memory gate is process-wide peak resident/working set for a fresh Python
process running the warm world, cold world, reload/replay and test overhead.
No claim of allocator-specific or whole-engine maximum-world qualification.
"""
from automatic_contention_consumer import *
import time

W,H,LEVELS,POPULATION=40,40,8,24
MAX_TICKS=900
MAX_SAVE=2*1024*1024
MAX_JOURNAL=512
MAX_PROCESS_BYTES=128*1024*1024

def peak_process_bytes():
    if sys.platform=='win32':
        from ctypes import wintypes as T
        class Counters(C.Structure):
            _fields_=[('cb',T.DWORD),('PageFaultCount',T.DWORD)]+[
                (name,C.c_size_t) for name in ('PeakWorkingSetSize','WorkingSetSize',
                    'QuotaPeakPagedPoolUsage','QuotaPagedPoolUsage',
                    'QuotaPeakNonPagedPoolUsage','QuotaNonPagedPoolUsage',
                    'PagefileUsage','PeakPagefileUsage')]
        kernel=C.WinDLL('kernel32',use_last_error=True)
        process=kernel.GetCurrentProcess
        process.argtypes=[]; process.restype=T.HANDLE
        query=C.WinDLL('psapi',use_last_error=True).GetProcessMemoryInfo
        query.argtypes=[T.HANDLE,C.POINTER(Counters),T.DWORD]; query.restype=T.BOOL
        result=Counters(); result.cb=C.sizeof(result)
        assert query(process(),C.byref(result),result.cb),C.get_last_error()
        return result.PeakWorkingSetSize
    import resource
    value=resource.getrusage(resource.RUSAGE_SELF).ru_maxrss
    return value if sys.platform=='darwin' else value*1024

def tile(x,y,z=4):return (z*H+y)*W+x
def xyz(t):
    z,r=divmod(t,W*H)
    y,x=divmod(r,W)
    return x,y,z

def read_provenance(w,t):
    recipe,uid=I(),I()
    status=provenance(w,*xyz(t),C.byref(recipe),C.byref(uid))
    return status,recipe.value,uid.value

def read_policy(w):
    p=arr(*([0]*8))
    assert policy(w,p,8)==8
    return list(p)

def admit_group(w,pid,priority,sites,deps=()):
    targets,stages,kinds=zip(*sites)
    ident=U(SENTINEL)
    rc=enqueue(w,priority,arr(*targets),arr(*stages),arr(*kinds),len(sites),
               arr(*deps) if deps else None,len(deps),C.byref(ident))
    assert rc==0 and ident.value==pid,(pid,rc)
    n=requests(w,pid,None,0)
    ids=arr(*([0]*n))
    assert n==len(sites) and requests(w,pid,ids,n)==n
    for rid,(t,s,k) in zip(ids,sorted(sites)):
        assert req(w,rid)==[rid,pid,t,s,k,priority,0]
    return list(ids)

def run(w):
    origin=snap(w)
    assert begin(w)==0
    prepare(w)
    A,B=tile(6,3),tile(6,7)
    first=[(A-1,A,11),(B-1,B,7)]
    specs={
        1:(255,first,()),
        2:(200,[(A+1,A,7)],()),
        3:(190,[(B+1,B,11)],()),
        4:(180,[(tile(10,3),tile(11,3),7),(tile(10,7),tile(11,7),12)],()),
        5:(170,[(tile(14,3),tile(15,3),7)],()),
        6:(245,[(tile(14,7),tile(15,7),11)],(2,3,4)),
        7:(240,first,(2,3)),
    }
    ids={p:admit_group(w,p,*specs[p]) for p in range(1,7)}
    assert configure(w,1,1,65536)==0 and lifecycle(w,1)==0
    cp=snap(w)
    cold=load(C.create_string_buffer(cp),len(cp))
    assert cold
    try:
        completed,activated,migrated={}, {}, {}
        cancel_tick=0
        supplied=0
        credit_growth=credit_resets=reloads=peak_active=peak_leases=0
        defer_while_active=0
        peak_save=len(cp)
        previous_credit=1
        for tick in range(1,MAX_TICKS+1):
            assert step(w,1)==step(cold,1)==0
            assert audit(w)==audit(cold)==0,tick
            image=snap(w)
            assert image==snap(cold),tick
            peak_save=max(peak_save,len(image))
            assert peak_save<=MAX_SAVE
            p=read_policy(w)
            assert p==read_policy(cold) and p[7]==tick and p[6]==1
            assert p[2]==p[3]==1 and p[4]==65536 and 1<=p[5]<=p[4]
            states={pid:project(w,pid)[2] for pid in ids}
            active=sum(s==1 for s in states.values())
            peak_active=max(peak_active,active)
            if p[5]>previous_credit:
                assert p[5]==min(2*previous_credit,p[4])
                credit_growth+=1
                if active:defer_while_active+=1
            if p[5]<previous_credit:
                assert p[5]==1
                credit_resets+=1
            previous_credit=p[5]
            leases={}
            for pid,rr in ids.items():
                for rid in rr:
                    row=req(w,rid)
                    if row[6]==1:
                        assert row[3] not in leases
                        leases[row[3]]=rid
                        assert all(states[d]==2 for d in specs[pid][2])
                if states[pid] in (1,2):
                    activated.setdefault(pid,tick)
                    assert all(states[d]==2 for d in specs[pid][2])
                if states[pid]==2:
                    completed.setdefault(pid,tick)
            peak_leases=max(peak_leases,len(leases))
            # Count physically placed members even during partial completion,
            # excluding old cancelled intents which repeat the retry targets.
            built_now=0
            for pid in ids:
                if pid==1 and cancel_tick:continue
                for t,_,k in specs[pid][1]:
                    status,kind,uid=read_provenance(w,t)
                    if status==2:
                        assert kind==k and uid>0
                        built_now+=1
            assert built_now<=supplied,(tick,built_now,supplied)
            if not cancel_tick:
                assert supplied==0 and built_now==0
                assert req(w,ids[2][0])[6]==req(w,ids[3][0])[6]==0
                g=[req(w,r)[6] for r in ids[1]]
                assert g in ([0,0],[1,1])
                if 1 in activated and tick>=activated[1]+24:
                    assert states[1]==1 and g==[1,1]
                    for q in (w,cold):
                        assert all(read_provenance(q,t)[0]==1 for t,_,_ in first)
                        assert cancel(q,1)==0
                        assert project(q,1)[2]==3
                        assert all(req(q,r)[6]==3 for r in ids[1])
                        assert all(read_provenance(q,t)[0]==0 for t,_,_ in first)
                        if q==w:
                            rejected(q,'duplicate cancelled project',-2,lambda:cancel(q,1))
                            bad=U(SENTINEL)
                            ts,ss,ks=zip(*first)
                            rejected(q,'cancelled predecessor',-2,
                                lambda:enqueue(q,240,arr(*ts),arr(*ss),arr(*ks),len(first),arr(1),1,C.byref(bad)),bad)
                        got=admit_group(q,7,*specs[7])
                        assert not set(got).intersection(ids[1])
                        if q==w:ids[7]=got
                        else:assert ids[7]==got
                    cancel_tick=tick
            # Delayed staged delivery, only after cancellation; eight kits
            # for eight ultimately completed members, no synthetic inventory.
            if cancel_tick and tick-cancel_tick in (0,32,64):
                count=4 if tick==cancel_tick else 2
                for q in (w,cold):
                    for x in range(supplied+1,supplied+count+1):
                        assert supply(q,4,x,1,4)==0
                supplied+=count
            for pid,alt in ((2,A+2),(3,B+2)):
                if pid in completed and pid not in migrated and tick>=completed[pid]+16:
                    for q in (w,cold):
                        rid=ids[pid][0]
                        assert req(q,rid)[6]==1 and migrate(q,rid,alt)==0
                        assert req(q,rid)[6]==2
                    migrated[pid]=tick
            if cancel_tick and len(migrated)<2:
                assert all(req(w,r)[6]==0 for r in ids[7])
            image=snap(w)
            assert image==snap(cold),tick
            peak_save=max(peak_save,len(image))
            assert peak_save<=MAX_SAVE and jc(w)<=MAX_JOURNAL
            if tick%16==0:
                state=snap(cold)
                restored=load(C.create_string_buffer(state),len(state))
                assert restored
                destroy(cold)
                cold=restored
                assert snap(cold)==state
                reloads+=1
            if len(completed)==6 and tick>=max(completed.values())+32:
                break
        assert set(completed)==set(range(2,8)),(tick,completed,activated,cancel_tick,migrated)
        assert cancel_tick and supplied==8 and len(migrated)==2
        assert activated[7]>max(migrated.values()) and activated[6]>=max(completed[d] for d in (2,3,4))
        assert credit_growth>=8 and credit_resets>=2 and defer_while_active>=4
        assert peak_active>=2 and peak_leases>=3 and reloads>=8
        kits=set()
        for pid in range(2,8):
            for t,_,kind in specs[pid][1]:
                status,k,uid=read_provenance(w,t)
                assert status==2 and k==kind and uid>0
                kits.add(uid)
        assert len(kits)==8 and project(w,1)[2]==3
        final=snap(w)
        commands=journal(w)
        assert len(commands)<=MAX_JOURNAL and len(final)<=MAX_SAVE
        q=replay(C.create_string_buffer(origin),len(origin),commands,len(commands),tick)
        assert q
        try:
            assert snap(q)==final and audit(q)==0
            peak=peak_process_bytes()
            assert 0<peak<=MAX_PROCESS_BYTES,(peak,MAX_PROCESS_BYTES)
        finally:destroy(q)
        print(f'PASS Stage582 automatic resource pressure ticks={tick} population={POPULATION} completed=6 members=8 cancelled=1 cancel_tick={cancel_tick} retry=PASS rejection_atomicity=PASS delayed_supply=PASS credit_growth={credit_growth} credit_resets={credit_resets} deferred_active={defer_while_active} reloads={reloads} peak_active={peak_active} peak_leases={peak_leases} migrations={migrated} activation_ticks={activated} completion_ticks={completed} peak_save_bytes={peak_save} save_limit={MAX_SAVE} final_save_bytes={len(final)} commands={len(commands)} journal_limit={MAX_JOURNAL} peak_process_bytes={peak} process_limit={MAX_PROCESS_BYTES} exact_replay=PASS distinct_kits=PASS')
    finally:destroy(cold)

if __name__=='__main__':
    start=time.monotonic()
    world=create(C.byref(Config(W,H,LEVELS,POPULATION,42)))
    assert world
    try:run(world)
    finally:destroy(world)
    print(f'Pressure process elapsed seconds={time.monotonic()-start:.3f}')
