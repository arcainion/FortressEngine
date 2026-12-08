# FortressEngine v0.35.8d.4d.2g.2c.2 — Integrated structural hydrology

Baseline: cumulative v0.35.8d.4d.2g.2c.1. Feature 80, ABI 1, new outer save envelope 61; existing journal command 40 activates unrestricted hydrology, with no new command number (latest 87). 107 registered native tests.

## Production changes
- Permit unrestricted hydrology in populated structural worlds after surface gravity activation, at tick zero. Legacy activation restrictions otherwise remain. Combined mode does not permit hydraulic boundaries or populated thermal activation.
- In all three geological collapse paths, transfer destination water to the vacated source volume before solid material occupies the destination. This is conservative voxel displacement, not a pressure or momentum model.
- Flood-depth threshold transitions invalidate rescue topology, cancel affected rescue/held-material assignments and reconcile stockpile availability. Physical support checks distinguish flooded open volume from solid volume.
- Serialize combined worlds in envelope 61 wrapping existing envelope 60; structural envelope 28 may nest unrestricted fluid envelope 16. Forward burial and structural-hauling loader context into the fluid payload; allow flooded structural inventory and destructible stockpile records. Require combined worlds to have the explicit outer marker, populated structural and surface gravity state, unrestricted hydrology, no thermal mode or hydraulic boundaries.
- Existing C ABI and Unity `EnableUnrestrictedHydrology()` remain usable; combined behaviour requires native feature >=80. Call it after enabling all structural and surface gravity prerequisites at tick zero.

## Actual qualification
CMake Release `-O1 -DNDEBUG`, GNU C++ 14.2.0. Separate targets compiled successfully. `validation/ctest-hydrology-collapse.txt` contains the three new branches: public-command depth-seven worker and original-resource landing; persistent concurrent rescue replacement with hydrology enabled (dry rescue site), 20 ticks; actual geological collapse into seven water units, 1 tick. Each branch checks ownership/conservation where applicable, byte-identical checkpoint restoration and public journal replay. `validation/ctest-hydrology-all.txt`: 7/7 suites passed, 0.18 seconds. The first compilation failure (duplicate test main) was fixed; log retained.

## Outstanding / next engineering target
Targeted validation only. Qualify actual evacuation and original item recovery following depth-seven landing, flooded persistent rescue at the actual rescue site, multiple coupled wet collapses, all collapse execution variants independently, flood-driven stockpile and workshop recovery, surface-aware emergency swimming/escape, malformed envelope 61 with valid checksums, and long-running conservation. In particular the legacy unrestricted escape search can explore unsupported open space; gravity corrects landing after movement, but route safety under flooding is not fully qualified. Combined fluid/thermal and hydraulic boundaries remain intentionally excluded. Full 107-suite regression, native shared library build, Windows and Unity execution not performed. Cross-version journals using new combined activation require feature 80. Do not classify these pending requirements as passed.

Recommended next: v0.35.8d.4d.2g.2c.3 — coupled flooded rescue, post-landing evacuation, original submerged inventory recovery and combined persistence hardening. Retain deterministic physical ownership and retry all seven selected suites plus unrestricted-hydrology compatibility suites.
