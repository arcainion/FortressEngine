# v0.35.8d.4d.2i.5 — Stage578 qualification compile recovery

**PARENT 78/79 CI PASS / QUALIFICATION FIX / CI PENDING / PUBLIC ABI GATED.** Parent 19fa08f18c565daa22cb3c9e93045efad97cca1a; Stage578 run49372863031 both jobs failed compiling the test executable, not an observed blueprint runtime failure. Clang successfully built the shared library. Clang job151950125716 undeclared patch32; MSVC job151950125097 C3861 at qualification.cpp:74. Stage578 behavioral modes not executed. [Failure and local helper evidence](validation/stage578/recovery-v2i5.json).

Fix: add self-contained, bounds-checked stage578_patch32 little-endian word writer; keep all 14 checksummed mutations, checksum corruption and four truncations. Add helper byte-order and bounds assertions; no weakened acceptance. Isolated identical helper compiled and ran with Clang/GCC C++17 -Wall -Wextra -Werror -O1 -DNDEBUG; correct bytes and both invalid offsets rejected. Full engine local build unavailable (GitHub DNS resolution failed). Stage578 CI runs all three modes after a successful compile, preserves per-mode logs, records exact probe blob and fails overall if any mode fails.

Production source blob 97947787c7c715538b28a3d78491e4e9ac14eb40 unchanged. No feature/ABI/export, persistence, Unity or journal changes; feature225 ABI1 exports292 envelope173 journal217. Preserve historical qualification and previous source candidate. No new behavioral pass asserted. Public project API deliberately deferred until exact corrected Stage578 qualification passes.

Next v2i.6: inspect all Stage578 mode outcomes on both compilers; correct any runtime or rollback failure before public feature226 ABI expansion. Then coordinate native exports, C# bindings, generated contracts and historical consumers.
