# FortressEngine v0.35.8d.4d.2g.3d.44 — precise emergency wake-up

Baseline: cumulative .3d.43 (feature 130). Feature 131; ABI 1; opt-in envelope 90 wraps 89 (16 bytes); activation command 116; df_enable_precise_access requires reactive mode and initial tick 0. Native header and Unity P/Invoke/managed activation added. Old modes retain behavior.

## Production changes
- ChunkGrid tracks up to 4096 individual tile mutation notifications during each internal phase in precise mode. The list is cleared at boundaries and is derived, nonserialized state. Duplicate events count toward the limit. If capacity is exceeded, use the complete prior conservative chunk-revision predicate for that phase. Logical event storage 16384 bytes, not total process memory. A mutation within an intersecting chunk but outside the Manhattan radius 10/foundation-column footprint need not wake a victim. This is exact *location* tracking within a conservative footprint, not exact dependency certificates for an evicted search or proof that every wake represents a repair.
- Worker boundary now prefilters changed eligible origins once in ID order; unchanged workers need not be reconsidered repeatedly for each cooldown. Prior behavior preserved, including released workers. No whole-engine speedup measured.

## Executable results
Release GCC 14.2, -O1 -DNDEBUG, Ninja, non-streaming builds. Four new CTest entries and eight neighboring entries passed (12/193; sum of batch wall times 52.56 s). See stage344-ctest-*.log. Historical tests not executed in this increment: 181.
- Actual distant water flow: no wake. Actual same-chunk remote flow at (16,32): victim 30's cooldown preserved by precise mode, cleared by coarse mode. Six precise event checks. Local flow tick 12: two cooldown wake-ups; target wakes in both modes. Overflow clone injects 4096 revision notifications and a subsequent local notification to qualify fallback, not actual 4097 physical changes. The initial failure used the wrong control expectation for genuine local flow; corrected from adaptive to reactive comparison and preserved initial failure log.
- Worker 74 enters radius 9 at tick 15, two cooldowns terminate; controlled starting position, ordinary movement, no claimed active-hauler interruption or recovery of victim 30.
- 1000-worker scenario with 72 burial victims: peak 64 frontiers, 4096 probe ceiling, priority guard, two public wake-ups at tick 11, 28 evictions, reachable victim 1 recovered tick 53, all 1000 living at milestone; 71 deliberately inaccessible. Controlled remote population placement. Original material UID preserved, checkpoint/replay exact.
- Existing 512-worker triple interruption with precise mode: alignment tick 331, three actual structure collapses at tick 332, six victims recovered and initial construction/industry complete at tick 629, twelve total walls at tick 790, 24 item identities accounted for and 9 water units conserved. Controlled hauler placement remains part of fixture.
- 86 historical unique journals exact through both compiled native libraries; five precise fixtures exact in feature 131 and rejected by 130. Two historical extended hydraulic comparisons and active three-structure restore also exact. 173 previous exports retained; one added. Malformed envelope length/nested tag and command fields rejected with valid checksum where applicable.

## Reproduction
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG'
cmake --build build --target FortressEngine -j1
cmake --build build --target structural_precise_access_tests -j1
cmake --build build --target structural_frontier_compaction_tests -j1
cmake --build build --target structural_reactive_access_tests -j1
ctest --test-dir build -R 'structural_(precise_access|reactive_access)' --output-on-failure
Use FE_EXTENDED_HYDRAULIC_FIXTURES to export new fixtures; validation/stage344-native-compare.py accepts feature 130 and 131 library paths.

## Outstanding
Exact evicted-frontier support certificates, recovery of newly awakened specific victims, actual structural collapse-triggered cooldown wake-up qualification, newly released worker wake-up qualification, vertical excavation, natural simultaneous transaction alignment, maximum-population process memory/performance, industrial ordinal optimization, pressure-gradient hydraulics, mechanical fracture, full native suite and Windows/MSVC/Unity runtime qualification. No mechanical safety or global optimality claims. Source-only cumulative archive.
