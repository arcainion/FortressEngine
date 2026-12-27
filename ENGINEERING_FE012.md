# FE-012 / A03.9 — Cross-platform archive durability and environmental production reconciliation

## Baseline review
Parent 8bf9010cd0665fe961c999bd0850e68ee1b45b27, tree
8bc41bb0e199a9e75d21329f3e7936126147a343. Retrieved 100 push workflows:
97 success, 3 failure. FE-011 run 52052251341 Linux 160945817849
passed; Windows 160945818186 passed 17/18 including durable archive.
FE-009 recovery 52052252639 Linux 160945821429 passed; Windows
160945821646 passed 15/16. FE-010 recovery 52052253168 Linux
160945823221 passed; Windows 160945823427 passed 16/17.
All Windows failures are fe009_unified_native_allocation_tests,
TERMINATE operation=batch injection=0 fired=1, exit 0xc0000409.
The first observed allocation is localized to the resize/serialization
path by inspection, not by a captured Windows stack.

## Allocation recovery candidate
Convert allocation failure at vector resize origin to status using
a noinline local catch. Clone and publication have source-local
noinline status boundaries, maintaining unchanged bytes/output on
failure and no-allocation move publication. Do not remove positions
or turn off optimization. Windows allocator captures raw frames
before throwing; termination disarms injector and symbolizes with
DbgHelp, /Zi and /DEBUG retained under optimized /O1. Root compiler
cause and Windows success are not established by Linux tests.
New process oracle runs even if another CTest gate fails, provided
the build succeeded; a failed contract step stays fatal.

## Independent authority
Optional DurableArchive::Authority service uses linearizable read and
durable atomic compare_exchange(expected,next). On operational
ambiguity the service throws, archive returns indeterminate, and caller
must re-read. FileAuthority is a local, separately provisioned
service adapter with process lock, revision increment validation and
atomic write/barrier. The authority path is distinct from both
data and local writer lock paths. It is the sole source of truth for
external mode: no local-head fallback, stale expected head conflicts,
missing referenced objects fail closed. Objects precede external CAS,
so conflicts leave only unreachable immutable objects.
The existing local FPH1 mode and bytes remain unchanged.

Protect the independent authority from rollback, deletion and
unauthorized writes. This provides resistance to rollback of the
data/local-head directory while the independent authority survives,
not resistance to rollback of the authority's own storage or a
malicious authority client. Same-host FileAuthority is not a deployed
remote, replicated, signed, HSM-backed or hardware monotonic service.
A custom implementation must satisfy the service contract. Do not
share object storage across unrelated local locks. No physical
power-loss or network-filesystem qualification.

Python drives actual child process _Exit on a thermal v23 kit conversion archive at all five seal and three
append stages and races two archive writers and two direct service
writers. Independent SHA256 and FPA1/FPT1 framing/ancestry oracle,
stale local head substitution, confirmed revision conflict and
missing-object recovery. Each successful recovered head reconciles one kit, two retired inputs and unchanged thermal energy. Runs on both CI platforms; local evidence
is POSIX only. Windows must execute the actual cross-process gate.

## Thermal custody
Shared envelope predicate accepts populated thermal v21-v23 wrapping
v16/v11 only, checking bounded thermal row lengths and exact inner
framing; native loader validates full semantic/counter integrity.
No expansion to telemetry v24+, structural wrappers, coupled item
enthalpy, or basalt provenance. Explicit import, extract and batch
require dry ambient sites (293 K, baseline 2344 energy units per
cell), no magma, steam or solidified rock. Existing recipe and item
authority unchanged. Native trace uses the underlying native thermal
simulation rather than inventing energy events. No new save format,
exports or ABI changes; native feature advances to 233.

Tests: v21/22/23 import/extract, hot source/destination rejection
without state/output modification, legacy API rejection, cross-world
kit batch and in-transit hot destination cancellation/dry delivery,
exact material reconciliation and energy/magma counter preservation,
trace step and authenticated replay. Endogenous timed v23 kit
production with worker reservation receipt, retirement of second
block, kit identity and exact thermal balance. This is ordinary
ambient material custody, not a qualified hot-item energy transport
or general structural/thermal hazard lifecycle.

## Qualification scope
Direct GCC 14.2 -std=c++17 -O1 -DNDEBUG shared build, CMake unavailable
locally; native ELF SHA256
1286b08aeb93d2252f11027c8cc072e741cb7cb3d52e2ba5a3f69ab04396935a.
Dedicated Linux/Windows CI extends FE-011 contract gates. Local UBSan
instrumentation covers coordinator/test translation unit only.
No licensed Unity runtime, hardware power loss, distributed authority,
or optimized MSVC recovery claimed. See validation/fe012 evidence.

## Next
FE-013 / A03.10 — Hazard-interrupted production custody and authority
service integration. Review FE-012 optimized Windows and actual
writer process runs; localize any remaining allocation failure at its
captured frames and preserve the full fault gate. Qualify thermal
and hydraulic changes during active reservations/in-transit recovery;
extend narrowly to coupled item energy with exact environmental plus
item-energy balance. Integrate independent service with explicit
loss/ambiguous-CAS recovery and provisioned rollback protection.
A03/GATE-2 remains open until these platform and scope gates close.
