# FE-019 / A03.16 — Basalt mass-provenance escrow and coupled allocation recovery

Parent FE-018: b45b878acebc38be547ddb44332d416cc251969c.
FE-018 Actions 52202136422 passed on GCC and MSVC (29 selected
native tests, 433 historical fixtures, 324 exports per platform).
Stage481 52202136953 and Stage496 52202138668 passed all jobs.
RBX Windows 52202136195 failed during wrong-media-type HTTP rejection:
the peer reset its connection instead of returning 415. Consume the
bounded authenticated request body before rejecting its media type;
keep the existing authorization, endpoint and size checks. Add a
deliberately split header/body regression.

## Native authority

Feature 237, ABI 1, 327 exported signatures. Introduce three
C/managed functions for tagged basalt extraction, import, and
cumulative custody totals. Exact loose UIDs, safe supported sites,
1–7 seventh-of-a-stone mass units, and fragment-scaled enthalpy
ceiling are validated. Source harvest is never fabricated by import.

Native geological accounting, including retained historical tags:

    retained = harvested + imported - recycled - exported

The independent geological constraint remains harvested <=
magmaRemoved - rockVolume. Counter overflow and underflow reject.
The two new counters are only encoded when nonzero: bare DF save v177;
old v113–123 bytes remain unchanged. Operations require the crafting-
capable v118/v177 coupled native profile, without advanced basalt
logistics. A canonical cloned candidate is validated and published
only after complete save/reload equality, preserving caller outputs
and original bytes on rejection. No native journal recording is
allowed during direct exchange.

## Escrow and recovery

FEI1 v4 extends receipt rows with one basalt-mass byte; v1–3 remain
unchanged. Tag and enthalpy travel together across transit,
cancellation (fresh UID at recovery site), and arrival (fresh UID at
destination). Tagged basalt may only cross basalt-capable worlds.
Reconciliation reports transit basalt units separately from item
count and transit enthalpy. Native import/export counters must match
the full receipt history, and repeated bindings must preserve mass.
A standalone post-transfer v177 world cannot be adopted without its
FEI1 custody history. Archived replay supplies exact command and
receipt provenance; raw checkpoints do not provide cryptographic
authentication by themselves.

A real three-unit geological harvest, staged publication failure,
sealed transit, reopened cancellation, re-departure and final arrival
exercise the combined world-plus-transit energy and basalt ledgers.
The native fault injector exhaustively visits the successful
transaction allocation trace on this fixture, asserting unchanged
caller outputs, identical rollback bytes and identical retry bytes.
The coordinator qualification workflow enables that sweep; ordinary
native test inventories exercise the custody scenario without the
allocator override. Stage476 explicit inventory adds one unique test.

## Scope

This iteration does not enable coordinated native ticking/production
on basalt v118/v177. It does not combine the new transfer envelope
with advanced basalt logistics/provenance or later structural
wrappers; activation of basalt logistics after custody is rejected.
Allocation injection covers the two new native transfer operations,
not every coupled variable-recipe, environmental or archive command.
Windows and full test inventory qualification require remote CI.

## Recommended next

FE-020 / A03.17 — Advanced basalt production provenance and
coupled-operation allocation hardening. Review FE-019 Linux/Windows,
RBX and full inventory workflows first. Extend the native custody
ledger to advanced basalt mass aggregation and structural production
without discarding tagged UID lineage; qualify conservation through
fragment merge, production, hazard interruption and archive replay.
Sweep the remaining coupled/variable and environmental transaction
allocation paths. A03/GATE-2 remains open.
