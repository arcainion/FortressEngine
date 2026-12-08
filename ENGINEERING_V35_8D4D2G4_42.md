# Current v0.35.8d.4d.2g.4.42 — Capacity-aware original-repair goal precedence

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 209, ABI 1, envelope 158, command 192; 270 native exports. Fresh Linux native 46/521 (36 CTest and ten separately compiled Clang direct cases); independent shared-library replay 39/393. Original repair goal precedence, actual 16-pair capacity rejection and unsafe published landing cancellation passed. Windows/Unity NOT_RUN. See `validation/stage447/release-gates.json`.

**Next:** v4.43 — Persistent bounded multi-stage downward access, with distinct supported stair columns, safe intervening transit, explicit capacity reservation for all remaining stages and autonomous alternative landing selection. Qualify actual horizontal-only original-kit reconstruction at 16/16 capacity and successful hazard-triggered alternate-route completion. Retain original physical identities, scoped rollback, deterministic checkpoint/replay and opt-in historical behavior.

## Production implementation

New opt-in `df_enable_capacity_aware_terrain_recovery` requires downward terrain recovery and no active terrain project; idempotent activation is journaled by command 192. Envelope 158 retains the existing payload and infers the new policy from the version. ABI layout remains unchanged. Unity bindings expose the matching activation method. The scheduler checks bounded downward original-repair candidates separately, then forward and staged repair-frontier candidates, before considering downward spare-pair and ordinary spare routes. Staged original-repair search also accepts a reachable repair stage with a disconnected original kit, using safe routes on both components. The shared search budget and 16-pair limit remain in force. This is priority ordering among bounded searches, not global optimality or a guarantee of exhaustive discovery. Existing flags and envelope 157 behavior are preserved when the new mode is disabled.

## Executed qualification

- All 1,437 baseline frozen inputs and archive CRC verified before editing.
- GCC Release `-O1 -DNDEBUG` engine and geological tests compiled. The grouped affected-target build timed out; both natural-access direct executables subsequently compiled separately under Clang `-O0 -DNDEBUG` and all ten cases passed. Six geological CTest and 30 linked CTest cases passed (46 total, 475 not executed). The old-mode geological and downward allocation fault cases were rerun; no new mode-specific allocation-failure sweep is claimed.
- Main opt-in fixture: geological loss at tick 120, downward project 374/470 at 149, actual carve 167, physical descent 168, all seven original structural kits installed by tick 450, worker health 9909. Every tick checkpoint round-trips, audit passes, journal replays to identical bytes. No extra supply in the main run.
- Separate competition control clones the active checkpoint, clears its project, supplies two spare kits at the remote landing, confirms a feasible spare-pair route and confirms original kit 4 wins. This does not prove optimal ranking between distant competing goals.
- Capacity control loads an existing physically valid 16-pair checkpoint, activates the feature and rejects new downward access before consuming search budget. It does not qualify full-capacity horizontal-only reconstruction.
- Post-publication lower-landing heating invalidates and cancels the project; the fixture contains no alternative found by the bounded search. This does not qualify successful alternate landing replan. The horizontal reverse frontier implementation lacks a dedicated end-to-end fixture.
- 39/393 retained fixture triples pass independent shared-library replay and canonical restore with logistics audits. Native consumer resolves all 270 exports; ABI smoke 100 checkpoint cycles, 20,000 paired ticks, 10,000 continuous ticks. C/C# source audit matches 270 signatures, 39 structures and 274 fields. Synthetic platform auditor 14/14; no actual Windows or Unity execution.

## Outstanding

Persistent multi-stage downward routes, global staircase allocation across projects, multiple workers, alternative landing recovery, full-capacity horizontal-only reconstruction, new-mode allocation-failure sweeps, large-world rollback memory and latency, 475 native cases and 354 replay fixtures not freshly run, Windows/MSVC and licensed Unity. No formal series closure or whole-tick rollback guarantee.

## Reproduction

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE='-O1 -DNDEBUG' -DFE_PLATFORM_QUALIFICATION=ON
cmake --build build --target FortressEngine geological_recovery_tests fortress_platform_probe -j1
ctest --test-dir build -R '^physical_bridge_geological_.*_tests$' --output-on-failure
python validation/stage447/replay-batch.py --one build/libFortressEngine.so stage447/fixtures/capacity_recovery.initial
build/fortress_platform_probe
```

Active Windows qualification tooling targets stage447, feature 209, 521 tests, 393 fixture triples and 1,440 frozen inputs. Historical stage evidence remains in the cumulative archive.
