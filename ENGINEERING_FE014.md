# FE-014 / A03.11 — Cross-platform recovery and coupled material-energy custody

## Baseline

Parent dd7d813d3a3ba9d6adc5d914dcf4d2df8c8601c6 independently
verified on master. 95/100 returned push workflows succeeded.
FE-013 52076287051, FE-012 52076285999, FE-011 52076286924,
FE-010 52076286011 and FE-009 52076286067 each passed Linux
and compiled on Windows, but failed optimized native allocation
recovery: depart injection 376, 0xc0000409. The captured stack was
fault::allocate -> CustodyLedger::CustodyLedger ->
LocalWorldSet::LocalWorldSet (line 123) -> LocalWorldSet::restore
-> PhysicalExchange::restore -> UnifiedProductionSession::append.
FE-013 Windows 19/20; FE-012 18/19; FE-011 17/18; FE-010
16/17; FE-009 15/16. Actual Windows FE-012 process-exit/CAS oracle
passed in FE-012 and FE-013 runs.

## Allocation recovery candidate

The captured line is the explicitly noexcept defaulted move
constructor. MSVC tree containers can allocate a sentinel on move
construction, unlike the tested GCC implementation. The forced
exception specification makes that allocation failure terminate before
the transaction catch can recover. Remove forced noexcept on the
four map-bearing move constructors (LocalWorldSet, PhysicalExchange,
ProductionExchange, ProductionSession), and infer assignment exception
specifications from their members. Static assertions enforce
nonthrowing publication assignment. No manual allocator or allocation
suppression; full exhaustive injection across all observed batch,
trace, depart and arrive allocation positions replaces sampling.
The candidate diagnosis is supported by the captured stack, but
MSVC rerun is necessary to establish closure.

## Durable client publication receipt

An optional AttemptSink is invoked after immutable objects are
durable but before the publication hook/CAS. If persistence fails,
no CAS occurs. FileAttempt implements an immutable, separately
provisioned per-attempt directory with independent lock, atomic
publication and digest-checked FPR1 format (113-byte genesis or
189-byte successor). Exact expected/candidate heads and revisions
are encoded; malformed data fails closed. Same receipt is
idempotent, different receipt cannot overwrite it. The caller
must use separate storage directories for client receipt, archive
lock, object data and authority, and retain the receipt for recovery.
SHA-256 detects accidental corruption, not malicious changes.
Actual subprocess exits immediately before and after append/seal
head publication, reload receipt, compare independent Python digest
and authoritative head, resolve status. Missing sink storage prevents
CAS; conflicting attempt blocked; identical retry permitted while
head is unchanged; corruption rejected. A read of unchanged head
does not prove delayed remote CAS impossible. No remote service,
authenticated network RPC, replication, client identity binding or
physical power-loss qualification.

## Coupled energy and magma custody

Add read-only public C ABI observation helper for lattice and item
enthalpy counters, with checked dimensions, overflow-safe balance
arithmetic and checked sum. Test it in existing structural
item-enthalpy activation, industry, disaster and basalt modes.
The native engine already couples item and lattice energy; this
observer validates both ledgers without reconstructing inventory or
adding a native ABI export. New archived ordinary thermal magma
intervention test injects magma at an in-transit destination, rejects
arrival without changing tail, drains magma, cancels and restores
source custody, verifies native energy ledgers and sealed replay.
Native feature 233 and ABI 1 unchanged; shared library hash identical
to FE-013. Structural enthalpy envelopes remain excluded from
coordinator exchange: cross-world transport of hot structural items,
energy escrow and structural salvage are not implemented. This is a
deliberate staged boundary pending platform recovery and a dedicated
enthalpy transport conservation contract.

## Qualification

Direct GCC 14.2 -O1 -DNDEBUG local build; no CMake/MSVC in local
environment. Dedicated Linux/Windows workflow extends FE-013 to
exhaustive allocation recovery, receipt subprocess exits and four
native structural item enthalpy modes. See validation/fe014 for
observed local evidence. Licensed Unity and physical power loss
remain unqualified. Historical replays are retained in CI; prior
FE-013 native artifact and fixture corpus unchanged.

## Recommended next

FE-015 / A03.12 — Qualified coupled item-energy transport and
cross-platform custody closure. Review all FE-014 and recovery runs,
resolve any remaining MSVC failure, define exact item enthalpy escrow
and native import/extraction semantics for a narrowly qualified
structural envelope, prove conservation and stale reservation
rejection across cancellation, replay and archive seal. Provision a
real independent authority with authenticated service calls and
client receipt retention. A03/GATE-2 remains open.
