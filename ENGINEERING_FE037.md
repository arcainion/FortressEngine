# FE-037 / A03.34 — Ephemeral native access lifetimes and mixed-mode geological custody composition

## Baseline

FE-036 master 0c0ae91f4a2a8c20c769534213b4f0cb89854c0c:
GitHub Actions 52474912955 completed successfully on both GCC/Linux and
MSVC/Windows, including native regressions, archive and recovery checks.
No recovery rerun was necessary.

## Implementation and qualification scope

The strict access geometry verifier now explicitly validates every
chronological access row's grammar and native actor/tile bounds, including
lifetimes that have no predecessor or terminal path receipt. In a
coupled general-access native fixture, one water unit at (6,7,6)
flows after rescue admission into the space above the first dig face.
The real scheduler admits, progresses and cancels a reservation in
one tick. Neither endpoint contains an active access path. The
public native trace, ordinary cold-restored tick, strict archive
promotion (op25), inactive terminal epoch, no-downgrade marker and
independent proof agree. Missing admission cells or release receipts
and undersized output buffers are rejected.

In a rectangular 20x16x8 world, ordinary native hauling stores a
stone in a designated hub. A single archive segment then certifies
the geological frontier, adds two hubs, applies heat/cooling,
executes 29 native consolidation/production ticks to consume the
stored stone, removes the now-empty original hub, removes an
additional hub and adds another. Removal while occupied is rejected.
All five hub edits, two environmental commands, production and
certificate are in the same linked seal; C++ replay verifies the
complete sequence.

The independent Python oracle applies hub edits in chronological
order, checks each membership predecessor and the exact terminal
membership for each affected world. It automatically applies this
check to hub/certificate/rotation-only segments. Mixed segments
require an explicit membership-preserving scope: arbitrary native
ticks may destroy or relocate hubs, so the oracle does not assume
that all mixed segments necessarily preserve them. The rectangular
mixed fixture exercises the stronger check and rejects a reordered
add/remove pair even with repaired CRCs and proof/checkpoint hashes.
Native full replay remains authoritative for intermediate occupancy.

The durable append protocol retains one command per CAS. Actual
process-exit recovery qualifies ephemeral promotion and hub removal
from a pending mixed certificate, designation and environmental
history. No new public ABI, command or native save envelope.

## Local evidence

- GCC C++17 Release -O1 -DNDEBUG item fixture compiled with allocation
  injection, durable executable compiled with GCC -O0.
- Native ephemeral promotion: 753 allocations, 12 sampled positions,
  11 atomic rejections with exact retry and one in-call recovery.
- Occupied-to-empty removal: 523 allocations, three sampled positions,
  three atomic rejections with exact retry. Pending mixed history
  restored before each injection; final tail converges exactly.
- FE-035 strict geometry, FE-036 native replacement (three profiles)
  and rectangular hub guard regressions pass.
- Independent FE-036/037 proof and mutation checks pass.
- Four actual writer process exits (pre/post CAS for each of two
  operations), exact retry, immutable attempt conflict and recovery pass.
- CMake/CTest and MSVC are not available locally; remote qualification
  remains required. Tests are in the existing development gate and
  scheduled/manual recovery workflow. No additional push workflow.

## Outstanding and recommended next target

FE-038 / A03.35 — Chronological native hub topology authority and
cross-profile ephemeral reservation coverage.

Certify independently observed native hub membership changes caused
by disaster/terrain and production phases (not merely commanded
op26 edits), so mixed segments can be verified without an externally
asserted membership-preserving scope. Extend real ephemeral access
coverage across emergency/corridor where viable, qualify repeat
admission after a sealed ephemeral lifetime, and durable recovery
after a mixed tail containing production/occupancy transitions.
Preserve the one-command CAS and single ordinary push workflow.
A03/GATE-2 remains open.
