# v0.35.8d.4d.2h.6 — Group cancellation compatibility and boundary qualification

Baseline 5baf526f754249c9d24ccf236052fce73a0c99f1. 48/50 push workflows passed. Stage546 clang and MSVC passed (44+163 allocation rejection positions, twelve malformed frames and six invalid inputs per platform). Stage481 and Stage496 native shard 6 stopped on the stale feature223 assertion; the historical replay batch also gates on 223 before reading a fixture. This candidate corrects exact pins to 224 without editing historical checkpoints or journals or relaxing byte comparisons. Replay diagnostics distinguish version, replay, restore and audit failures.

Stage546 extended: successful actual shared-library ctypes and managed console binding cases, exact framed journal, duplicate rejection with canonical bytes unchanged, audit and replay. Native 32-site public group exercises insufficient cap at 999968 journal entries and exact fit at 999967, checking preservation of the synthetic prefix, full suffix and same-state silent cancellation. Synthetic journal prefix is only a capacity fixture, not an executable historical journal. No additional licensed Unity execution claimed.

Production source, native ABI1, feature224, 289 exports and envelope171 unchanged. Current tests and CI pending; no local compiler access to repository (network unavailable). No formal series closure. Strict original repair claim policy remains deferred until cumulative regressions and these boundary/consumer tests pass.

Next: inspect current Stage481/496/546 outcomes, repair any actual failures, then implement persistent opt-in strict original repair claims with backward-compatible envelope validation.
