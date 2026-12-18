"""Black-box feature228 history/validation gate through the linked C ABI only."""
import ctypes as C
import sys

L = C.CDLL(sys.argv[1])
P, I, U = C.c_void_p, C.c_int32, C.c_uint32
UP = C.POINTER(U)

class Config(C.Structure):
    _fields_ = [('width', I), ('height', I), ('levels', I), ('dwarves', I), ('seed', U)]

class Command(C.Structure):
    _fields_ = [('tick', U), ('kind', I), ('a', I), ('b', I), ('c', I)]

class Dwarf(C.Structure):
    _fields_ = [(name, I) for name in
                'id x y z food drink sleep social work health stamina mood stress mining crafting farming activity'.split()]

def bind(name, result, *args):
    f = getattr(L, name)
    f.restype, f.argtypes = result, args
    return f

assert bind('df_feature_version', U)() >= 228
assert bind('df_abi_version', U)() == 1
create = bind('df_create', P, C.POINTER(Config))
destroy = bind('df_destroy', None, P)
enable = bind('df_enable_construction_projects', I, P)
shared = bind('df_enable_shared_staging', I, P)
enqueue = bind('df_enqueue_shared_group', I, P, U, UP, UP, UP, I, UP, I, UP)
cancel = bind('df_cancel_shared_group', I, P, U)
migrate = bind('df_migrate_completed_shared_staging', I, P, U, U)
configure = bind('df_configure_automatic_shared_scheduler', I, P, U, U, U)
lifecycle = bind('df_configure_automatic_shared_lifecycle', I, P, U)
policy = bind('df_copy_automatic_shared_policy', I, P, UP, I)
requests = bind('df_copy_shared_requests', I, P, U, UP, I)
info = bind('df_copy_shared_request_info', I, P, U, UP, I)
size = bind('df_save_size', I, P, UP)
save = bind('df_save', I, P, P, U)
load = bind('df_load', P, P, U)
begin = bind('df_journal_begin', I, P)
jc = bind('df_journal_count', I, P)
copy = bind('df_journal_copy', I, P, C.POINTER(Command), I)
replay = bind('df_replay', P, P, U, C.POINTER(Command), I, U)
dwarves = bind('df_copy_dwarves', I, P, C.POINTER(Dwarf), I)
audit = bind('df_audit_logistics', I, P)

SENTINEL = 0xDEADBEEF

def arr(*values):
    return (U * len(values))(*values)

def snap(w):
    n = U()
    assert size(w, C.byref(n)) == 0
    b = C.create_string_buffer(n.value)
    assert save(w, b, n.value) == 0
    return b.raw

def journal(w):
    n = jc(w)
    assert n >= 0
    b = (Command * n)()
    assert copy(w, b, n) == n
    return b

def rejected(w, label, expected, call, ident=None, guard=None):
    state, commands = snap(w), bytes(journal(w))
    assert call() == expected, label
    assert snap(w) == state and bytes(journal(w)) == commands, label
    if ident is not None:
        assert ident.value == SENTINEL, label
    if guard is not None:
        assert all(v == SENTINEL for v in guard), label

def prepare(w):
    names = (
        'df_enable_populated_structural',
        'df_enable_incremental_structural',
        'df_enable_localized_structural',
        'df_enable_structural_cooldown',
        'df_enable_burial',
        'df_enable_burial_survival',
        'df_enable_rescue',
        'df_enable_rescue_pathfinding',
        'df_enable_concurrent_rescue',
        'df_enable_persistent_rescue',
        'df_enable_adaptive_rescue',
        'df_enable_structural_evacuation',
        'df_enable_structural_hauling',
        'df_enable_structural_nutrition',
        'df_enable_destructible_stockpiles',
        'df_enable_dynamic_construction_staging',
        'df_enable_resilient_logistics',
        'df_enable_logistics_audit',
        'df_enable_surface_navigation',
        'df_enable_surface_gravity',
        'df_enable_foundation_support',
        'df_enable_support_graph',
        'df_enable_structural_debris',
        'df_enable_surface_debris',
        'df_enable_debris_impact',
        'df_enable_built_kit_provenance',
        'df_enable_staircase_support',
        'df_enable_unrestricted_hydrology',
        'df_enable_flooded_debris_impact',
        'df_enable_hydraulic_debris_burial',
        'df_enable_extended_hydraulic_displacement',
        'df_enable_emergency_access',
        'df_enable_corridor_access',
        'df_enable_general_access',
        'df_enable_cost_aware_access',
        'df_enable_persistent_access',
        'df_enable_dynamic_access',
        'df_enable_fair_access',
        'df_enable_durable_access',
        'df_enable_immediate_access',
        'df_enable_managed_access',
        'df_enable_cooled_access',
        'df_enable_adaptive_access',
        'df_enable_reactive_access',
        'df_enable_precise_access',
        'df_enable_vertical_access',
        'df_enable_stacked_access',
        'df_enable_mixed_level_access',
        'df_enable_extended_approach',
        'df_enable_complete_prefix_access',
        'df_enable_indexed_prefix_access',
        'df_enable_stair_reconstruction',
        'df_enable_reconstruction_policy',
        'df_enable_general_reconstruction',
        'df_enable_structural_history',
        'df_enable_strict_repair_claims',
        'df_enable_fair_construction_scheduling',
    )
    for name in names:
        assert bind(name, I, P)(w) == 0, name
    assert enable(w) == 0 and shared(w) == 0

def run(w):
    origin = snap(w)
    assert begin(w) == 0
    guard = arr(*([SENTINEL] * 10))
    ident = U(SENTINEL)
    for label, fn in [
        ('null enable', lambda: shared(None)),
        ('null cancel', lambda: cancel(None, 1)),
        ('null migrate', lambda: migrate(None, 1, 1)),
        ('null configure', lambda: configure(None, 1, 1, 1)),
        ('null lifecycle', lambda: lifecycle(None, 0)),
        ('null policy', lambda: policy(None, guard, 10)),
        ('null list', lambda: requests(None, 0, guard, 10)),
        ('null info', lambda: info(None, 1, guard, 10)),
        ('null enqueue', lambda: enqueue(None, 0, guard, guard, guard, 1, None, 0, C.byref(ident))),
    ]:
        rejected(w, label, -1, fn, ident, guard)
    assert policy(w, guard, 10) == 8 and list(guard) == [0]*8+[SENTINEL]*2
    assert requests(w, 0, None, 0) == -2
    prepare(w)
    empty = arr(SENTINEL)
    assert requests(w,0,None,0) == 0
    assert requests(w,0,empty,0) == 0 and empty[0] == SENTINEL
    ds = (Dwarf * 4)()
    assert dwarves(w, ds, 4) == 4
    z = ds[0].z
    # Same deterministic geometry as Stage593 history, but no private preflight
    # or fixture mutation; reversed input deliberately exercises canonical order.
    sites = [(z*48*48+y*48+x, z*48*48+y*48+x+1)
             for y in range(3,45,3) for x in range(3,44,4)]
    a, b = sites[0]
    t, s, k = arr(a), arr(b), arr(7)
    cases = [
        ('null targets', -1, lambda: enqueue(w,0,None,s,k,1,None,0,C.byref(ident))),
        ('null stages', -1, lambda: enqueue(w,0,t,None,k,1,None,0,C.byref(ident))),
        ('null recipe', -1, lambda: enqueue(w,0,t,s,None,1,None,0,C.byref(ident))),
        ('null id', -1, lambda: enqueue(w,0,t,s,k,1,None,0,None)),
        ('zero count', -1, lambda: enqueue(w,0,t,s,k,0,None,0,C.byref(ident))),
        ('negative count', -1, lambda: enqueue(w,0,t,s,k,-1,None,0,C.byref(ident))),
        ('count 33', -1, lambda: enqueue(w,0,t,s,k,33,None,0,C.byref(ident))),
        ('negative deps', -1, lambda: enqueue(w,0,t,s,k,1,None,-1,C.byref(ident))),
        ('deps 65', -1, lambda: enqueue(w,0,t,s,k,1,t,65,C.byref(ident))),
        ('null deps', -1, lambda: enqueue(w,0,t,s,k,1,None,1,C.byref(ident))),
        ('priority 256', -1, lambda: enqueue(w,256,t,s,k,1,None,0,C.byref(ident))),
        ('target limit', -1, lambda: enqueue(w,0,arr(48*48*8),s,k,1,None,0,C.byref(ident))),
        ('stage limit', -1, lambda: enqueue(w,0,t,arr(0xFFFFFFFF),k,1,None,0,C.byref(ident))),
        ('recipe 6', -1, lambda: enqueue(w,0,t,s,arr(6),1,None,0,C.byref(ident))),
        ('recipe 15', -1, lambda: enqueue(w,0,t,s,arr(15),1,None,0,C.byref(ident))),
        ('same tile', -1, lambda: enqueue(w,0,t,t,k,1,None,0,C.byref(ident))),
        ('duplicate target', -1, lambda: enqueue(w,0,arr(a,a),arr(b,b+1),arr(7,7),2,None,0,C.byref(ident))),
        ('duplicate dependency', -1, lambda: enqueue(w,0,t,s,k,1,arr(1,1),2,C.byref(ident))),
        ('bad geometry', -2, lambda: enqueue(w,0,t,arr(b+1),k,1,None,0,C.byref(ident))),
        ('unknown dependency', -2, lambda: enqueue(w,0,t,s,k,1,arr(256),1,C.byref(ident))),
        ('zero cancellation', -1, lambda: cancel(w,0)),
        ('unknown cancellation', -2, lambda: cancel(w,256)),
        ('zero migration', -1, lambda: migrate(w,0,b)),
        ('unknown migration', -2, lambda: migrate(w,1,b)),
        ('migration range', -1, lambda: migrate(w,1,48*48*8)),
        ('period limit', -1, lambda: configure(w,1025,1,1)),
        ('invalid disable', -1, lambda: configure(w,0,1,1)),
        ('zero initial', -1, lambda: configure(w,1,0,1)),
        ('inverted credit', -1, lambda: configure(w,1,2,1)),
        ('ceiling limit', -1, lambda: configure(w,1,1,134217729)),
        ('lifecycle range', -1, lambda: lifecycle(w,2)),
        ('lifecycle without cadence', -2, lambda: lifecycle(w,1)),
    ]
    for label, rc, fn in cases:
        rejected(w,label,rc,fn,ident)
    # Exercise all 4096 retained records through public transactions.
    def admit(project, priority, group):
        reverse = list(reversed(group))
        t, s = arr(*(v[0] for v in reverse)), arr(*(v[1] for v in reverse))
        ident = U(SENTINEL)
        rc = enqueue(w,priority,t,s,arr(*([7]*len(group))),len(group),None,0,C.byref(ident))
        assert rc == 0 and ident.value == project, (project,rc)
    for project in range(1,129):
        group = sites[:32] if project < 128 else sites[32:64]
        admit(project, project, group)
        if project <= 126:
            assert cancel(w,project) == 0
    assert audit(w) == 0
    full = snap(w)
    commands = journal(w)
    a,b = sites[64]
    rejected(w,'full history',-2,lambda: enqueue(w,0,arr(a),arr(b),arr(7),1,None,0,C.byref(ident)),ident)
    def check_history(q):
        all_ids = arr(*([SENTINEL]*4098))
        assert requests(q,0,None,0) == 4096
        assert requests(q,0,all_ids,4095) == -1 and all(v==SENTINEL for v in all_ids)
        assert requests(q,0,all_ids,4098) == 4096
        assert list(all_ids) == list(range(1,4097))+[SENTINEL]*2
        for project in range(1,129):
            ids = arr(*([SENTINEL]*33))
            assert requests(q,project,None,0) == 32
            assert requests(q,project,ids,33) == 32
            assert list(ids) == list(range((project-1)*32+1,project*32+1))+[SENTINEL]
            group = sites[:32] if project < 128 else sites[32:64]
            for rid,(target,stage) in zip(ids,group):
                record = arr(*([SENTINEL]*9))
                assert info(q,rid,None,0) == 7
                assert info(q,rid,record,9) == 7
                assert list(record) == [rid,project,target,stage,7,project,3 if project<=126 else 0,SENTINEL,SENTINEL]
        guard = arr(*([SENTINEL]*9))
        for label,rc,fn in [
            ('policy negative',-1,lambda: policy(q,guard,-1)),
            ('policy short',-1,lambda: policy(q,guard,7)),
            ('policy null',-1,lambda: policy(q,None,8)),
            ('list negative',-1,lambda: requests(q,0,guard,-1)),
            ('list null',-1,lambda: requests(q,0,None,4096)),
            ('list missing',-2,lambda: requests(q,129,guard,9)),
            ('info zero',-1,lambda: info(q,0,guard,9)),
            ('info missing',-2,lambda: info(q,4097,guard,9)),
            ('info negative',-1,lambda: info(q,1,guard,-1)),
            ('info short',-1,lambda: info(q,1,guard,6)),
            ('info null',-1,lambda: info(q,1,None,7)),
        ]:
            rejected(q,label,rc,fn,guard=guard)
    check_history(w)
    rejected(w,'request is not project',-2,lambda: cancel(w,4096))
    rejected(w,'cancelled history is not live',-2,lambda: cancel(w,1))
    rejected(w,'queued request cannot migrate',-2,lambda: migrate(w,4096,sites[63][0]-1))
    assert snap(w)==full and bytes(journal(w))==bytes(commands)
    # Exact bound values, idempotency, and disable coupled with lifecycle.
    assert configure(w,1024,134217728,134217728)==0 and lifecycle(w,1)==0
    state, log = snap(w), bytes(journal(w))
    assert configure(w,1024,134217728,134217728)==0 and lifecycle(w,1)==0
    assert snap(w)==state and bytes(journal(w))==log
    p=arr(*([SENTINEL]*9))
    assert policy(w,p,9)==8 and list(p)==[1,0,1024,134217728,134217728,134217728,1,0,SENTINEL]
    assert configure(w,0,0,0)==0
    assert policy(w,p,9)==8 and list(p)==[1,0,0,0,0,0,0,0,SENTINEL]
    final, commands = snap(w), journal(w)
    for restore in (
        lambda: load(C.create_string_buffer(final),len(final)),
        lambda: replay(C.create_string_buffer(origin),len(origin),commands,len(commands),0),
    ):
        q = restore()
        assert q
        try:
            assert snap(q)==final
            check_history(q)
            assert policy(q,p,9)==8 and list(p)==[1,0,0,0,0,0,0,0,SENTINEL]
        finally:
            destroy(q)
    print('PASS Stage582 automatic ABI history projects=128 requests=4096 malformed=PASS canaries=PASS overflow=PASS policy=PASS checkpoint_replay=PASS')

if __name__ == "__main__":
    world = create(C.byref(Config(48,48,8,4,42)))
    assert world
    try:
        run(world)
    finally:
        destroy(world)
