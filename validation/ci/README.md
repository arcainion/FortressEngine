# Qualification cadence

| Trigger | Workflow | Work |
| --- | --- | --- |
| Ordinary engine push/PR to master | development-gate.yml | 2 jobs: GCC and MSVC; 15 targeted CTests, 2 scoped allocation shards, 12 independent archive checks, focused durable process-crash cases, ABI smoke |
| Roblox integration path push | rbx001-gateway.yml | Integration-specific qualification |
| Weekly (Sunday 16:23 UTC) | fe014-recovery.yml | Full FE recovery, exhaustive allocation and archive checks, Linux and Windows |
| Monthly (day 1, 17:41 UTC) | stage496-portability.yml | Full portability sharded qualification and ABI |
| Manual | historical stage/FE workflows | Original suites retained for targeted investigations |

The new gate cancels superseded runs on the same ref. The guarded one-time
branch-cleanup workflow remains isolated by its own path. Do not add
ordinary push triggers to archived stage workflows. `workflow_policy.py`
checks the expected trigger inventory. The broad tests are deliberately
not a per-push gate; dispatch full recovery/portability before any formal
series closure, or when investigating a failure. Scheduled runs depend on
GitHub's normal schedule availability and repository configuration.
