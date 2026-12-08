# v0.35.7a — Derived structural occupancy index

Rebuild a sparse ordered tile-to-worker index at the start of active populated structural processing. Include deceased workers to retain occupancy protection. Update membership immediately on evacuation; iterate worker IDs in ascending order, preserving prior scan ordering. Ordinary worker movement occurs after structural processing, so the next active tick rebuilds the index. The index is derived, not serialized; ABI, feature version, journal and save format are unchanged.

Linux Release: all six existing structural suites passed (3.32 s). These cover evacuation, fatal impacts, geological conservation, checkpoint continuation and replay. No new multi-worker regression, whole-suite test, Windows/Unity test or performance benchmark was executed. Localized retries remain outstanding. Index rebuild allocates ordered containers and may increase cost for sparse collapse workloads; no speedup is claimed.
