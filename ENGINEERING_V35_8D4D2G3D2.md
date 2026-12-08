# v0.35.8d.4d.2g.3d.2 — Structural surface salvage

Baseline: v0.35.8d.4d.2g.3d.1, unchanged archive. Native feature 89, ABI 1. New opt-in `df_enable_surface_debris` (requires column debris, tick zero), journal command 91, save envelope 65 wrapping 64. Unity binding is additive. Envelope overhead 20 + 8 bytes per surface association. Existing column-only saves retain their original semantics.

Completed floor/platform/bridge construction associates the original kit item index with its target. First recorded surface destruction releases that item to the physical inventory. Existing gravity and accessibility indexing resolve landing and transportation eligibility. Shared active material ownership audit rejects cross-column/surface aliases; inactive historical associations are retained. Loader validates bounded association records and checksums, then performs provenance audit after nested world restoration. No mass fragments or falling-debris impact mechanics are introduced.

## Executed qualification

Release -O1 -DNDEBUG, Linux. `structural_surface_debris_tests`: dry and wet column/platform/floor salvage and worker/item fall (122 ticks each), separate floor/bridge salvage (64 ticks). Original identities, water volume, auditing, checkpoint bytes and public journal replay verified. Valid-checksum malformed association, duplicate active ownership, and cross-column/surface alias rejection. All 17 prior selected suites and new suite pass (18/18, 2.91 seconds). Standalone library loaded: ABI 1, feature 89, new export available. See validation/ctest-surface-alias.txt, validation/ctest-surface89-final.txt and validation/surface89-native-exports.txt. Multi-target gravity safety build timed out; individual retry succeeded. Earlier working-tree duplicate patch/configuration attempt was discarded; final source was compiled and tested. Logs of earlier fixture retries retained.

## Limitations

Salvage remains a complete kit abstraction; no debris-induced burial, rescue causality, fragmented material mass, or surface-salvage reuse scenario yet. Earlier column reuse qualification is retained and rerun. No mechanical loads or maximum spans, cache performance benchmark, localized navigation invalidation, full 114-suite run, Windows build or Unity runtime test. Historical saves are not retroactively assigned surface material provenance.
