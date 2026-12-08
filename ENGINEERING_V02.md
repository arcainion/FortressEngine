# FortressEngine 0.2 engineering increment

## Verified
Release Linux build: original regression and persistence regression passed. Persistence test uses a 19x17x19 world, checkpoints at tick 27 with mining and production queued, then applies identical commands and advances 500 ticks in batch versus individual steps. Canonical bytes match. All eight chunks are compared tile by tile against coordinate reads, including zero padding. Truncation, checksum corruption, insufficient capacity and invalid chunk coordinates are rejected.

## Native contract
ABI stays 1; feature version is 2. Existing exports and layouts remain unchanged. Save format v1: 4-byte magic DFSF, u32 version, config (20 bytes), RNG (4), stats (44), logical tiles (28 each in x-fast order), dwarf records (68 each), task records (8 each), order count (4), orders (12 each), FNV-1a32 checksum (4). All words little endian. Signed words use the native fixed-width representation. Load validates dimensions, lengths, checksum, bounded fields, reservation uniqueness and pending order counts; checksum is not authentication. No v0.1 save format existed. Native handles remain single-thread owned. Save size and copy must occur without intervening mutations. Load returns new owned handle or null. Maximum size bounded by config and queue limits. SaveState returns bytes; caller is responsible for durable/atomic disk writes. No guarantee for hostile input beyond implemented validation; do not treat saves as trusted network messages.

Chunk storage is eagerly allocated, 16x16x16, padded edges, x-fast local coordinates. Global indices and traversal order remain unchanged. df_copy_chunk returns 4096 or -1. Caller clips edge padding. Ordered mining index preserves original scan order and is rebuilt on load. This is not sparse streaming, dirty tracking or hierarchical navigation. A* still allocates dense scratch buffers; no large-world performance benchmark yet.

Unity: replace scripts and DLL together; new component requires feature version >=2. SaveState/LoadState/CopyChunk operate on Unity main thread. LoadState swaps native handle only after native validation and managed array allocation. UI time accumulator resets on load. Runtime state only, no disk UI. Windows MSVC build and Unity runtime not tested here.

## Next milestone
Implement versioned command journal with tick/sequence stamps and checkpoint-based replay, per-chunk revisions and dirty snapshot delivery, then reusable A* workspace and path caching. Verify Windows DLL and Unity integration using Build-Windows.ps1. Acceptance: exact canonical bytes after replay, no lost chunk mutations, unchanged original tests, measured pathfinding and snapshot throughput, and successful Unity play-mode save/load.
