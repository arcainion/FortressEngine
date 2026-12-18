"""Scaled public ABI physical contention, dependency and multi-member gate."""
from automatic_contention_consumer import *

W,H,LEVELS,POPULATION=32,32,8,16
def tile(x,y,z=4):
    return (z*H+y)*W+x

def xyz(t):
    z,r=divmod(t,W*H)
    y,x=divmod(r,W)
    return x,y,z

def admit_group(w,pid,priority,sites,deps=()):
    targets,stages,recipes=zip(*sites)
    out=U(SENTINEL)
    rc=enqueue(w,priority,arr(*targets),arr(*stages),arr(*recipes),len(sites),
               arr(*deps) if deps else None,len(deps),C.byref(out))
    assert rc==0 and out.value==pid,(pid,rc)
    count=requests(w,pid,None,0)
    ids=arr(*([0]*count))
    assert count==len(sites) and requests(w,pid,ids,count)==count
    expected=sorted(sites)
    for rid,(target,stage,recipe) in zip(ids,expected):
        assert req(w,rid)==[rid,pid,target,stage,recipe,priority,0]
    return list(ids)

def built_member(w,target,kind):
    recipe,uid=I(),I()
    assert provenance(w,*xyz(target),C.byref(recipe),C.byref(uid))==2
    assert recipe.value==kind and uid.value>0
    return uid.value

def run(w):
    origin=snap(w)
    assert begin(w)==0
    prepare(w)
    A,B=tile(6,3),tile(6,7)
    # One atomic mixed-recipe project occupies both independent staging
    # groups. Opposite-side peers and later high-priority arrivals compete
    # for each stage. Project 5 has a join dependency on projects 2 and 3.
    specs={
        1:(200,[(A-1,A,11),(B-1,B,7)],()),
        2:(190,[(A+1,A,7)],(1,)),
        3:(180,[(B+1,B,11)],()),
        4:(100,[(tile(10,3),tile(11,3),7)],()),
        5:(255,[(tile(10,7),tile(11,7),11)],(2,3)),
        6:(250,[(A+W,A,7)],(4,)),
        7:(240,[(B+W,B,12)],(4,)),
    }
    ids={}
    for pid in range(1,6):
        ids[pid]=admit_group(w,pid,*specs[pid])
    assert configure(w,1,16384,16384)==0 and lifecycle(w,1)==0
    for x in range(1,7):
        assert supply(w,4,x,1,4)==0
    cp=snap(w)
    cold=load(C.create_string_buffer(cp),len(cp))
    assert cold
    try:
        completed,activated,migrations={}, {}, {}
        late=False
        reloads=peak_active=peak_leases=peak_save=0
        for tick in range(1,901):
            assert step(w,1)==step(cold,1)==0
            assert audit(w)==audit(cold)==0,tick
            state=snap(w)
            assert state==snap(cold),tick
            peak_save=max(peak_save,len(state))
            if not late and all(req(w,rid)[6]==1 for rid in ids[1]):
                for q in (w,cold):
                    for pid in (6,7):
                        got=admit_group(q,pid,*specs[pid])
                        if q==w: ids[pid]=got
                        else: assert ids[pid]==got
                    assert supply(q,4,7,1,4)==0 and supply(q,4,8,1,4)==0
                late=True
            states={pid:project(w,pid)[2] for pid in ids}
            active=sum(v==1 for v in states.values())
            peak_active=max(peak_active,active)
            leases={}
            for pid,rr in ids.items():
                for rid in rr:
                    row=req(w,rid)
                    if row[6]==1:
                        assert all(states[d]==2 for d in specs[pid][2]),(tick,pid,states)
                        assert row[3] not in leases,(tick,row,leases)
                        leases[row[3]]=rid
                if states[pid] in (1,2):
                    activated.setdefault(pid,tick)
                    assert all(d in completed for d in specs[pid][2]),(tick,pid,completed)
                if states[pid]==2:
                    completed.setdefault(pid,tick)
            peak_leases=max(peak_leases,len(leases))
            # Both members must acquire atomically, and neither stage may
            # transfer until the explicit migration of that member.
            if 1 not in migrations:
                group_states=[req(w,rid)[6] for rid in ids[1]]
                assert group_states in ([0,0],[1,1]),(tick,group_states)
            if 1 not in activated:
                assert all(req(w,rid)[6]==0 for rid in ids[1])
            if 1 not in migrations:
                assert req(w,ids[2][0])[6]==req(w,ids[3][0])[6]==0
                if late:
                    assert req(w,ids[6][0])[6]==req(w,ids[7][0])[6]==0
                if 1 in completed and 4 in completed and tick>=completed[1]+16:
                    assert late
                    for q in (w,cold):
                        for rid,alternate in zip(ids[1],(A-2,B-2)):
                            assert req(q,rid)[6]==1
                            rc=migrate(q,rid,alternate)
                            assert rc==0,(tick,rid,rc)
                            assert req(q,rid)[6]==2
                    migrations[1]=tick
            for pid,peer,alt in ((6,2,A+W-1),(7,3,B+W-1)):
                if late and pid not in migrations:
                    assert req(w,ids[peer][0])[6]==0,(tick,pid,peer)
                    if pid in completed and tick>=completed[pid]+16:
                        for q in (w,cold):
                            rid=ids[pid][0]
                            assert req(q,rid)[6]==1
                            rc=migrate(q,rid,alt)
                            assert rc==0,(tick,pid,rc)
                            assert req(q,rid)[6]==2
                        migrations[pid]=tick
            assert snap(w)==snap(cold),tick
            if tick%16==0:
                saved=snap(cold)
                restored=load(C.create_string_buffer(saved),len(saved))
                assert restored
                destroy(cold)
                cold=restored
                assert snap(cold)==saved
                reloads+=1
            if len(completed)==7 and tick>=max(completed.values())+32:
                break
        assert len(completed)==7 and len(migrations)==3 and reloads>=8,(tick,completed,migrations,activated)
        assert activated[6]>migrations[1] and activated[7]>migrations[1]
        assert activated[2]>migrations[6] and activated[3]>migrations[7]
        # Completion is processed before selection and activation within a
        # due boundary; the join can legally activate on the last completion tick.
        assert activated[5]>=max(completed[2],completed[3]),(activated,completed)
        assert peak_active>=2 and peak_leases>=3,(peak_active,peak_leases)
        kits={built_member(w,t,k) for _,sites,_ in specs.values() for t,s,k in sites}
        assert len(kits)==8
        final=snap(w)
        commands=journal(w)
        q=replay(C.create_string_buffer(origin),len(origin),commands,len(commands),tick)
        assert q
        try:
            assert snap(q)==final and audit(q)==0
        finally: destroy(q)
        print(f'PASS Stage582 multigroup automatic contention ticks={tick} population={POPULATION} projects=7 members=8 recipes=3 peak_active={peak_active} peak_leases={peak_leases} reloads={reloads} migrations=4 migration_ticks={migrations} completion_ticks={completed} activation_ticks={activated} peak_save_bytes={peak_save} final_save_bytes={len(final)} journal_commands={len(commands)} dependencies=PASS atomic=PASS distinct_kits=PASS cold=PASS replay=PASS')
    finally: destroy(cold)

if __name__=='__main__':
    world=create(C.byref(Config(W,H,LEVELS,POPULATION,42)))
    assert world
    try: run(world)
    finally: destroy(world)
