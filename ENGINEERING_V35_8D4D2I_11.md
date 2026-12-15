# v0.35.8d.4d.2i.11 — Explicit phased project dependency policy

**PARENT 82/82 PASS / PHASE POLICY QUALIFICATION CANDIDATE / CI PENDING.** Parent 0945af1ad79f6326f957f9290c6f2f08a4a0f650. Stage582 run 49436479094, Clang job 152174663620, MSVC job 152174663964 both successful; Stage581 run 49436478839, Stage579 run 49436481131 and Stage496 run 49436479172 successful. See [receipt](validation/stage583/parent-acceptance.json).

## Contract
- A phase is one existing typed construction project; edges reference earlier project IDs. All members must have live recipe-matched, positive kit provenance before explicit completion. Partial progress, and even all members built without explicit completion, do not unlock dependents.
- Activation is explicitly requested; highest-priority ready draft wins, lower ID breaks equal-priority ties. Independent active phases are not a barrier to other ready phases. Dependencies are conjunctive and immutable. Draft sites remain physically gated.
- Cancellation is explicit and non-cascading. Any live completed member prevents cancellation of that project. A cancelled prerequisite permanently blocks its existing draft child until explicit cancellation of that child; new direct dependencies on cancelled prerequisites are rejected. No implicit demolition, rewiring, or cancellation of dependents. Transitive permanently-blocked admission policy is not changed.
- Completion is a historical milestone, not a perpetual live-support guarantee. This iteration does not permit planning on unbuilt physical supports or shared staging; does not introduce automatic completion or new cancellation semantics.

## Qualification
Stage583 independently drives the actual shared library through ctypes, with the eight Stage581-qualified workfaces and recipes. Four physical phases (two roots, join, tail), six distinct installed kits, two cancelled draft projects, reversed input/dependency ordering, priority tie, partial root checkpoint and one-tick clone continuation, physical draft gates, complete/cancel rejection preserving checkpoint and journal, explicit publication at full physical completion, final checkpoint/fresh replay, and three impossible journal mutations. No production changes. Feature227 / ABI1 / 304 exports / envelope173 / registry v1/v2 / journal211–217 unchanged. Frozen v2h closure unchanged.

CI compiles native Release -O1 Clang and MSVC and checks the current binding inventory. Stage583 is pending; no local full-engine compile, runtime result or licensed Unity execution claimed.

## Next
If Stage583 passes both compilers, qualify shared staging and scheduling fairness with competing phased projects, bounded resource ownership and starvation diagnostics. If it fails, recover the original fixture without weakening gates. 

## Workflow recovery
Initial Stage583 run 49445492504 failed before any job started due to two orphaned `with:` keys left by the workflow adaptation. Removed those keys and redundant exit checks; native build commands, probe, physical acceptance, and parent qualification are unchanged. Recovery CI pending.
