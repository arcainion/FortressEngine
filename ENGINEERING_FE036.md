# FE-036 / A03.33 — Native intra-tick access re-admission and certified cross-mode custody boundaries

## Baseline

FE-035 master 17e11edd02a1774fdd929d5a9e67c32b33dba89c:
GitHub Actions 52471624687 passed both GCC/Linux and MSVC/Windows.
No recovery rerun was necessary. The ordinary development gate is the
only push-triggered qualification workflow; recovery remains scheduled/manual.

## Implementation

Operation 26 expressly rejects removal of a stockpile whose native
occupancy flag is set, before invoking any native mutation. Existing
exact inventory, reservation, energy, membership and checkpoint checks
remain in force. No new command, native save envelope, or ABI change.

The native scheduler fixture creates a prior access reservation, stages
an alternate worker and supplies a blocking item above the initial
excavation face. Emergency and corridor profiles exercise the native
trace observer without activating later features. The coupled general
profile additionally stages the previously admitted route in a valid
checkpoint with heat at the original worker, because immediate
environmental commands would otherwise cancel it before the tick.
Each profile produces an actual same-tick release and different-worker
admission, verifies the strict admission and terminal geometry grammar,
and compares an ordinary native tick on a cold restored checkpoint.
General access is also exercised via the public trace API, mandatory
geometry promotion, archive link replay and independent proof.

The hub guard tests cover rejection of both directions with native
hauling, direct rescue or general access active, plus rejection of
occupied removal, duplicate add, absent removal and out-of-range add.
A rectangular 20x16x8 world tests accepted add/remove at an unrelated
empty site while preserving stocked identity and occupancy. Rejected
operations retain exact archive tail and native checkpoint.

The independent oracle derives width, height and levels from a
checksum-verified DFSF base image in the native envelope chain. It
validates the checked stockpile envelope's ordering and bounds and uses
the actual native dimensions to compare requested add/remove membership
at linked endpoints. This is a focused independent reader, not a
replacement for the complete C++ native decoder. It rejects reversed
rectangular edits and checks the previous FE-035 extended hub fixture
using the same generalized reader.

## Local qualification

- GCC C++17 Release -O1 -DNDEBUG final fixture compiled with allocation
  injection enabled. Native full ticks replace worker 2 with worker 3
  at tick 2 in all three access modes; hub guards pass.
- FE-035 strict geometry verifier and FE-034 mandatory geometry and
  compact bidirectional geological fixtures pass. Compact regression
  samples 16 add and 16 remove allocation positions (14/15 atomic
  rejections, 2/1 in-call recoveries respectively); historical full
  sweep is not repeated this round.
- Independent native replacement and rectangular hub chains, legacy
  mandatory geometry and compact binding oracle pass, including
  checksum-valid forgery and ancestry rejection checks. FE-035 extended
  binding and generalized hub oracle pass at frontier 9,991 (8,991
  post-change native merges, two complete ring turnovers, re-export).
- CMake/CTest and MSVC are not installed locally. Both new cases are
  registered in the existing Linux/Windows development gate and
  scheduled/manual recovery workflow. Full remote qualification is
  required; no standalone recovery run is triggered.

## Outstanding and recommended next target

FE-037 / A03.34 — Ephemeral native access lifetimes and mixed-mode
geological custody composition. Qualify admission followed by release
with no live route at either tick endpoint; extend independent hub
verification to multiple edits and mixed native commands per seal,
including an occupied-to-empty lifecycle after a native custody
transition. Expand recovery and allocation coverage without adding
a push workflow. A03/GATE-2 remains open.
