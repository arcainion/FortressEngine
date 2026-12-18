"""Sustained contention under real step, supply and explicit migration.
All actions use the public ABI; no private synthetic state or internal hooks.
"""
from automatic_abi_consumer import *

step = bind('df_step', I, P, U)
supply = bind('df_supply_structural_item', I, P, I, I, I, I)
project_info = bind('df_copy_construction_project_info', I, P, U, UP, I)
provenance = bind('df_get_construction_provenance', I, P, I, I, I, C.POINTER(I), C.POINTER(I))

def req(w, rid):
    out = arr(*([0]*7))
    assert info(w,rid,out,7)==7
    return list(out)

def project(w, pid):
    out = arr(*([0]*7))
    assert project_info(w,pid,out,7)==7
    return list(out)

def admit(w, pid, target, stage, priority):
    out=U(SENTINEL)
    rc=enqueue(w,priority,arr(target),arr(stage),arr(7),1,None,0,C.byref(out))
    assert rc==0 and out.value==pid,(pid,rc)

def built(w,target):
    z,rem=divmod(target,24*24)
    y,x=divmod(rem,24)
    recipe,uid=I(),I()
    assert provenance(w,x,y,z,C.byref(recipe),C.byref(uid))==2
    assert recipe.value==7 and uid.value>0
    return uid.value

def run(w):
    origin=snap(w)
    assert begin(w)==0
    prepare(w)
    admit(w,1,2395,2396,200)
    admit(w,2,2397,2396,190)
    admit(w,3,2429,2430,100)
    assert configure(w,1,16384,16384)==0 and lifecycle(w,1)==0
    # Only supply three distinct physical kits initially. Add the final
    # contender's kit later, after its admission during the ongoing lease.
    for x in range(1,4):
        assert supply(w,4,x,1,4)==0
    cp=snap(w)
    cold=load(C.create_string_buffer(cp),len(cp))
    assert cold
    try:
        tick=0
        completed_at={}
        first_migration=second_migration=0
        late=False
        reloads=0
        # Hold a completed but still leased stage for at least 32 due ticks,
        # then repeat the same explicit transfer to a third competing project.
        for _ in range(512):
            assert step(w,1)==step(cold,1)==0
            tick+=1
            assert audit(w)==audit(cold)==0 and snap(w)==snap(cold),tick
            if not late and req(w,1)[6]==1:
                for q in (w,cold):
                    admit(q,4,2420,2396,255)
                    assert supply(q,4,4,1,4)==0
                late=True
            for p in range(1,5 if late else 4):
                if project(w,p)[2]==2:
                    completed_at.setdefault(p,tick)
            if not first_migration:
                assert req(w,2)[6]==0
                if late:
                    assert req(w,4)[6]==0
                if 1 in completed_at and 3 in completed_at and tick>=completed_at[1]+32:
                    assert late and req(w,1)[6]==1
                    for q in (w,cold):
                        assert migrate(q,1,2394)==0
                        assert req(q,1)[6]==2
                    first_migration=tick
            elif not second_migration:
                # Later high-priority request wins only after explicit
                # release; the incumbent cannot be preempted.
                assert req(w,2)[6]==0
                if 4 in completed_at and tick>=completed_at[4]+32:
                    assert req(w,4)[6]==1
                    for q in (w,cold):
                        assert migrate(q,4,2421)==0
                        assert req(q,4)[6]==2
                    second_migration=tick
            if tick%16==0:
                # Recreate the comparison world from canonical bytes while
                # queued/leased/terminal states coexist; transient continuation
                # is not carried across the load.
                state=snap(cold)
                restored=load(C.create_string_buffer(state),len(state))
                assert restored
                destroy(cold)
                cold=restored
                assert snap(cold)==state==snap(w)
                reloads+=1
            if len(completed_at)==4 and tick>=max(completed_at.values())+32:
                break
        assert late and len(completed_at)==4 and first_migration and second_migration and reloads>=10, (tick,completed_at,first_migration,second_migration)
        assert completed_at[3]<=first_migration and completed_at[4]>first_migration and completed_at[2]>second_migration
        assert len({built(w,t) for t in (2395,2397,2429,2420)})==4
        assert snap(w)==snap(cold)
        final=snap(w)
        commands=journal(w)
        q=replay(C.create_string_buffer(origin),len(origin),commands,len(commands),tick)
        assert q
        try:
            assert snap(q)==final and audit(q)==0
        finally: destroy(q)
        print(f'PASS Stage582 sustained automatic contention ticks={tick} completed=4 late_priority=PASS held_due_ticks=64 reloads={reloads} migrations={first_migration},{second_migration} completion_ticks={completed_at} cold=PASS replay=PASS distinct_kits=PASS')
    finally: destroy(cold)

if __name__=='__main__':
    world=create(C.byref(Config(24,24,8,8,42)))
    assert world
    try: run(world)
    finally: destroy(world)
