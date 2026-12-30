# FE-041 / A03.38 — Transient native custody and topology authority across connected worlds

Baseline: FE-040, d7345542f870cfc3a3428bb993056425c90f950f.
GitHub Actions run 52668870587 completed successfully on Ubuntu and Windows.

## Implementation

* Op35 allows affected-site stockpile membership edits in a certified
  topology world. Reject an occupied hub, active item location or destination,
  actor position, rescue face or access path cell. Compare all unrelated
  item rows, exact actor reservation/path tuples, dwarf observations, hub
  membership/occupancy, geological history, energy and logical tick before
  publication. Legacy op32 retains its quiet-world behavior.
* Ops36–38 encode source and destination explicitly for departure, arrival
  and cancellation. Normal session APIs select these commands when both
  endpoints carry topology authority. The unchanged endpoint must retain its
  exact native image; the changed endpoint must retain all other item rows,
  actor observations, hub membership/occupancy and logical time. Existing
  physical exchange auditing retains geological mass and enthalpy lineage.
  Reject affected sites without publishing the candidate. Older op3–5
  proofs remain replay-compatible; mixed-authority transfers retain legacy
  wire format. This is not a new mandatory connected-authority marker.
* Expose affected edit, departure and settlement through durable archive
  append wrappers, reusing its expected-head and attempt-sink protocol.
* Independent oracle validates two-world receipt stages and endpoint
  bindings and reconciles covered hub membership across connected commands,
  including forged destination rejection. Legacy global settlements still
  conservatively exclude mixed segments from exact membership checks.

## Qualification

Local GCC C++17 release builds of the native item suite (O1 before final
fixture adjustment, O0 with final adjustment) and durable attempt suite (O0)
passed compilation. Native connected custody and affected access fixtures
passed, including real basalt mass 3+2 departure, blocked arrival with
unchanged tail, retry after hub removal, cancellation, cold reopen and
zero escrow mass; active general access epoch retained through unrelated
hub insertion/removal and affected face rejection. Four preceding modes
passed (mutation topology, mutation merge, mutation production, topology
access); corresponding independent oracles and both new oracles passed.
Durable attempt default magma intervention/blocked arrival/cancellation
regression passed. Python syntax and git diff checks passed.

CI: extend the existing single ordinary push qualification workflow and
existing Linux group; no additional workflow or dispatch. Remote results
must be checked against this commit, not assumed from the baseline.

## Recommended next engineering target

FE-042 / A03.39 — Cross-phase topology chronology and durable connected
custody attempts.

* Preserve exact relative native ordering between topology mutations,
  actor reservations and production events rather than a topology suffix.
* Add a persistent connected-world authority marker with explicit
  historical migration/downgrade policy and strengthen independent mixed
  legacy transfer coverage.
* Qualify durable connected departure/arrival/cancellation and affected
  hub edits across attempt loss, process interruption, allocations and
  expected-head races; the wrappers are provided here, but those new
  operation-specific crash sweeps are not yet qualified.
* Qualify naturally occurring ephemeral hub memberships and emergency/
  corridor transient admission/release; environmental mutation ordering.
* Maintain one ordinary CI workflow, compatible historical archives,
  stable C ABI and scoped gate claims. A03/GATE-2 remains open.
