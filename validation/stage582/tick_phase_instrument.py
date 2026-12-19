"""Add the exact test-only tick phase boundaries to a pinned engine source.

Used only on archived baseline source after its Git blob is verified. Nothing
else is modified. Every anchor must occur exactly once so drift fails closed.
"""
from pathlib import Path
import sys

MARKS = (
    ("void tick(){++s.tick;", "void tick(){FE_TICK_PHASE(1);++s.tick;"),
    ("  structural_step();prune_natural_stairs();", "  FE_TICK_PHASE(2);structural_step();prune_natural_stairs();"),
    ("accessBoundary();rescue_step();", "accessBoundary();FE_TICK_PHASE(3);rescue_step();"),
    ("reactive_terrain_boundary(accessPhaseRevision);flow();", "reactive_terrain_boundary(accessPhaseRevision);FE_TICK_PHASE(4);flow();"),
    ("flow();accessBoundary();thermal_step();", "flow();accessBoundary();FE_TICK_PHASE(5);thermal_step();"),
    ("invalidate_water_routes();grow();reopen_destroyed_stairs();", "invalidate_water_routes();FE_TICK_PHASE(6);grow();reopen_destroyed_stairs();"),
    ("  // Derived each tick from authoritative state, no persistence fields needed.", "  FE_TICK_PHASE(7);\n  // Derived each tick from authoritative state, no persistence fields needed."),
    ("  if(sharedThermalEgress){\n   std::array<bool,1000> serviced", "  FE_TICK_PHASE(8);if(sharedThermalEgress){\n   std::array<bool,1000> serviced"),
    ("  production();resolve_surface_gravity();reconcile_item_heat();", "  FE_TICK_PHASE(9);production();resolve_surface_gravity();reconcile_item_heat();"),
    ("reconcile_interrupted_terrain_workers();reconcile_terrain_goal();}\n};", "reconcile_interrupted_terrain_workers();reconcile_terrain_goal();FE_TICK_PHASE(0);}\n};"),
    ('static thread_local void (*global_shared_due_probe)()=nullptr;', '''static thread_local void (*global_shared_due_probe)()=nullptr;
static thread_local void (*global_shared_tick_phase_probe)(unsigned)=nullptr;
#define FE_TICK_PHASE(n) do{if(global_shared_tick_phase_probe)global_shared_tick_phase_probe(n);}while(0)'''),
    ('#define FE_GLOBAL_SHARED_SITE(label) ((void)0)', '#define FE_GLOBAL_SHARED_SITE(label) ((void)0)\n#define FE_TICK_PHASE(n) ((void)0)'),
)


def instrument(source):
    for old, new in MARKS:
        if source.count(old) != 1:
            raise RuntimeError(f"tick profile anchor changed: {old}")
        source = source.replace(old, new, 1)
    return source


if __name__ == "__main__":
    p = Path(sys.argv[1])
    p.write_text(instrument(p.read_text()))
