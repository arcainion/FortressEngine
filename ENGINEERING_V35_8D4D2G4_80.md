# v4.80 — empty portal candidate storage and qualification correction

Baseline 048451d4ab209f8d2f55a40657f9dcf1ca68ed60. Stage484 paired jobs passed at both scales. Median cold 8.23951 -> 9.7302 ms (128), 57.7244 -> 59.9002 ms (256); sparse dirty 0.781313 -> 0.654946 ms and 3.95273 -> 3.30716 ms. Peak RSS 21212 -> 21308 KiB and 139932 -> 141592 KiB; copy requested +2072/+16408 bytes and +1 allocation. Large-world six cold and six dirty fault samples passed. Stage484 side19 failed because public surface topology edits invalidate connectivity globally (not incremental); correct the fixture, exercise actual legacy hydrology incremental excavation separately.

Production change: empty candidate lists use an immutable static empty vector with an ownerless aliasing shared_ptr, eliminating individual allocations/control blocks for empty chunks. Nonempty vectors retain ordered geometry and live physical predicates. No save or ABI changes. Stage485 adds explicit cache payload/slot capacity accounting (not allocator overhead), paired comparisons, and public surface and legacy dependency checks. Full remote structural support and actual mutation fault atomicity remain open; no new measured performance or series closure claim.

Prior receipts: https://github.com/arcainion/FortressEngine/actions/runs/48195307410 . New qualification pending.
