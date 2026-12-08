# 3d series release-owner disposition

Candidate: v0.35.8d.4d.2g.3d.104; production baseline: v3d.101.

Engineering recommendation: accept scoped maximum-world rollback memory evidence against the proposed 256 MiB reference budget (7,296 KiB additional resident memory and 26,151,768 bytes peak net tracked usable heap). The completed workload is one canonical actual collapse in a 256 × 256 × 64 world with 1,000 workers, with burial, ownership, checkpoint equivalence and restoration. This does not establish total incremental live memory across all allocators or all collapse configurations. The latency tests separately meet the proposed 10 ms scan P95 and 50 ms landing P95 limits.

All executable technical gates are complete; the production code is frozen. The existing release register reserves formal scoped memory disposition to the release owner. No separate explicit owner approval has been recorded. Suggested approval statement: “I accept the scoped rollback memory qualification for the 3d series and approve formal closure of v0.35.8d.4d.2g.3d.104.” No additional engineering increment or platform rerun is required to record this decision on unchanged inputs.

Next development family: v0.35.8d.4d.2g.4 — generalized multi-cell physical bridges.
