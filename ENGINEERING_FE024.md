# FE-024 / A03.21 — Certified long-horizon reservation and geological authority

## Baseline qualification

FE-023 master 4f3dd8bc818bc60a453acda45dc194bd00a59352:
GitHub Actions 52256358184 completed successfully, with 47/47 selected
tests on Linux and Windows and successful actual process-loss oracles.
Stage582 (52256354334), Stage496 (52256354264) and Stage481
(52256357698) completed successfully. No failing run was found in
the reviewed FE-023 push qualification runs.

## Explicit checkpoint certification

Unified/archived production operation 15 certifies a world's entire
available geological history before its first truncation. Certification
requires the native provenance profile and complete ring history; it
establishes an FEI1 v5 frontier and binds existing imported provenance
without stepping the native world, advancing a reservation epoch, or
inventing a production receipt. Duplicate certification, foreign worlds,
and truncated uncertified histories fail without changing the session.
The existing replay, archive seal, and durable expected-head CAS paths
are used; no native ABI or checkpoint layout changed. Prior op1–14
proofs retain their encoding.

Independent FPT1 verification now replays the epoch table across the
authenticated previous checkpoint: exact counter, observation flag,
last event, and unchanged rows. It independently advances established
geological frontiers by observed merge rows and reconciles existing
imported mass bindings by harvest/merge events; new certificates must
be authorized by a geological command. Native replay remains required
for the initial native frontier and new binding authority.

## Qualification

New certified_rollover mode: real 4096-row native history, physical
import, explicit certificate without native mutation, duplicate rejection,
actual 4097th native merge, cold archive restore, and re-export. Four
linked checkpoints and proof segments are independently verified.
Checksum-valid forged epochs and a forged frontier with repaired proof
endpoint, CRCs and hashes are rejected.

Existing native 12289-row ring regression also tests explicit refusal
to certify truncated uncertified prehistory. This is distinct from a
coordinator-tracked imported binding crossing two complete turnovers.

The process oracle checks actual process exits pre-/post-CAS for
operations 13, 14 and 15. Two independent producer processes with
distinct local locks and immutable attempt directories stage distinct
candidates from the same head and release together: exactly one CAS
wins and the other receipt resolves superseded. An explicit pre-CAS
process loss with a competing producer also resolves superseded, not
confirmed. The tests use an independent FileAuthority, not an assumption
of distributed remote filesystem semantics.

48 selected recovery CTests and 612 Stage476 inventory entries.
The existing fault sweep and platform workflow remain enabled; no
qualification thresholds are weakened.

## Recommended next target

FE-025 / A03.22 — Multi-turnover imported custody and hazard-driven
reservation reacquisition. Qualify a tracked imported binding across
two full coordinator-authorized ring turnovers (not merely the native
suffix), same-tick hazard release/reacquisition and nutrition/rescue
authority where supported. Expand allocation fault qualification for
explicit certification, and review FE-024 Linux/Windows qualification.
A03/GATE-2 remains open.
