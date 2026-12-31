"""Cross-platform focused iteration gate; broad/full sweeps stay in FE-014."""
from pathlib import Path
import os
import subprocess
import sys

root = Path(__file__).resolve().parents[2]
build = Path(sys.argv[1]).resolve()
windows = os.name == "nt"
binary = build / "Release" if windows else build
def exe(name):
    return binary / (name + (".exe" if windows else ""))
def run(*args, cwd=root):
    print("+", " ".join(map(str, args)), flush=True)
    subprocess.run(list(map(str, args)), cwd=cwd, check=True)

# Keep selected cross-domain, public API and historical regressions on each push.
pattern = r"^(fe001_canonical_command|fe003_deterministic_simulation|fe004_local_world_adapter|fe005_physical_exchange|fe013_hazard_authority|fe014_durable_attempt|structural_item_enthalpy_(activation|hazard_reacquire|multi_turnover|environment_rescue|access_authority|access_path|cross_level_path|mass_change|access_geometry|changing_turnover|mandatory_geometry|bidirectional_geology|extended_binding|geometry_lifetimes|native_readmission|hub_guards|ephemeral_access|mixed_hubs|hub_topology|ephemeral_repeat|topology_production|phase_topology|topology_access|mutation_topology|mutation_merge|mutation_production|connected_custody|affected_access|ordered_topology|marked_custody|hub_lifetimes|ephemeral_profiles|environment_hub_lifetimes|causal_environment|causal_bridge|integrated_custody|certified_bridge|fluid_bridge|autonomous_bridge|simultaneous_geology|geological_chain|bridge_readmission|integrated_harvest|precontend_geology|continuous_arbitration|natural_bridge|multi_input|connected_rescue|dry_readmission|integrated_arbitration)|production_recovery|replay|structural_burial_survival)_tests$"
run("ctest", "--test-dir", build, "-C", "Release", "--output-on-failure", "--no-tests=error", "-R", pattern)
# Scoped allocation checks in the regular gate; the full sweep is scheduled/manual.
for mode in ("nutrition_authority", "rescue_authority"):
    run(exe("structural_item_enthalpy_tests"), mode, 0, 64, cwd=build)
for name in ("fe013-hazard", "fe025-hazard", "fe026-scale", "fe027-nutrition", "fe027-nutrition-hazard", "fe028-rescue", "fe028-rescue-hazard", "fe029-environment", "fe029-access", "fe030-access", "fe030-hazard", "fe031-path", "fe032-cross", "fe032-mass", "fe033-geometry", "fe033-scale", "fe034-mandatory", "fe034-binding", "fe035-extended", "fe036-readmission", "fe036-hubs", "fe037-ephemeral", "fe037-mixed", "fe038-topology", "fe038-repeat", "fe038-production", "fe039-phase", "fe039-access", "fe040-mutation", "fe040-merge", "fe040-production", "fe041-custody", "fe041-access", "fe042-ordered", "fe042-custody", "fe043-hubs", "fe043-access", "fe044-environment", "fe044-access", "fe045-access", "fe046-connected", "fe047-bridge", "fe048-water", "fe048-magma", "fe049-autonomous", "fe050-geology", "fe051-chain", "fe051-readmission", "fe052-connected", "fe052-coal", "fe053-arbitration", "fe053-natural", "fe054-multi", "fe054-rescue", "fe054-dry", "fe055-dry", "fe055-integrated", "fe056-product", "fe056-repeat"):
    run(sys.executable, root / "validation/fe010/archive_oracle.py", build / name)
run(sys.executable, root / "validation/fe014/attempt_oracle.py", "--focused", exe("durable_attempt_tests"), build / "fe027-nutrition", build / "fe028-rescue", build / "fe029-access", build / "fe030-access", build / "fe031-path", build / "fe032-mass", build / "fe033-geometry", build / "fe034-mandatory", build / "fe034-binding")
for name, op in (("fe037-ephemeral", "ephemeral"), ("fe037-mixed", "mixed-hubs"), ("fe038-topology-crash", "hub-topology"), ("fe038-production-crash", "hub-production-remove"), ("fe039-phase", "phase-topology"), ("fe040-mutation", "mutation-topology"), ("fe040-merge", "mutation-merge-remove"), ("fe040-production-crash", "mutation-production-remove")):
    run(sys.executable, root / "validation/fe014/attempt_oracle.py", "--operation", exe("durable_attempt_tests"), build / name, op)
run(sys.executable, root / "validation/fe014/attempt_oracle.py", "--connected", exe("durable_attempt_tests"), build / "fe042-custody", build / "fe042-ordered")
for op in ("hub-lifetime-promote", "hub-lifetime-edit"):
    run(sys.executable, root / "validation/fe014/attempt_oracle.py", "--operation", exe("durable_attempt_tests"), build / "fe043-hubs", op)
run(sys.executable, root / "validation/fe014/attempt_oracle.py", "--connected-race", exe("durable_attempt_tests"), build / "fe043-hubs")
run(sys.executable, root / "validation/fe014/attempt_oracle.py", "--causal-race", exe("durable_attempt_tests"), build / "fe043-hubs")
run(sys.executable, root / "validation/fe014/attempt_oracle.py", "--operation", exe("durable_attempt_tests"), build / "fe043-hubs", "causal-environment")
run(sys.executable, root / "validation/fe014/attempt_oracle.py", "--operation", exe("durable_attempt_tests"), build / "fe043-hubs", "connected-intervention")
run(sys.executable, root / "validation/fe014/attempt_oracle.py", "--intervention-race", exe("durable_attempt_tests"), build / "fe043-hubs")
for op in ("bridge-cycle", "bridge-admission"):
    run(sys.executable, root / "validation/fe014/attempt_oracle.py", "--operation", exe("durable_attempt_tests"), build / "fe048-bridge", op)
run(sys.executable, root / "validation/fe014/attempt_oracle.py", "--bridge-race", exe("durable_attempt_tests"), build / "fe048-bridge")
run(sys.executable, root / "validation/fe014/attempt_oracle.py", "--fe050", exe("durable_attempt_tests"), build / "fe049-autonomous", build / "fe050-geology")
run(sys.executable, root / "validation/fe014/attempt_oracle.py", "--operation", exe("durable_attempt_tests"), build / "fe049-autonomous", "bridge-hub-guard")
run(sys.executable, root / "validation/fe014/attempt_oracle.py", "--fe052", exe("durable_attempt_tests"), build / "fe052-connected")
run(sys.executable, root / "validation/fe014/attempt_oracle.py", "--fe053", exe("durable_attempt_tests"), build / "fe053-arbitration")
run(sys.executable, root / "validation/fe014/attempt_oracle.py", "--fe054", exe("durable_attempt_tests"), build / "fe054-multi")
run(sys.executable, root / "validation/fe014/attempt_oracle.py", "--fe055", exe("durable_attempt_tests"), build / "fe055-dry")
run(sys.executable, root / "validation/fe014/attempt_oracle.py", "--fe056", exe("durable_attempt_tests"), build / "fe055-integrated")
run(exe("fortress_platform_probe"))
