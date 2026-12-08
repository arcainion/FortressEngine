# FortressEngine v0.35.8d.4d.2g.3d.96 — Series closure mode

**CLOSURE_NATIVE_QUALIFIED_PLATFORM_ACCEPTANCE_OPEN / SERIES_OPEN.** Unchanged production freeze candidate. 107 newly executed passes; 283 retained distinct matching-input passes; 390/390 combined. 0 uncovered, 0 failed or incomplete in completed batches. 296 retained replays, not rerun. Formal rollback memory disposition and Windows/Unity acceptance open. See `ENGINEERING_V35_8D4D2G3D96.md` and `validation/stage396/release-gates.json`. No new gameplay functionality.

---

## Qualification-only increment
The v3d.95 ZIP was CRC-checked and every archived file matched the working tree before this increment. The frozen 1,112-file manifest and existing library SHA-256 matched. No production, test, CMake, managed binding or replay fixture changes. Feature 173 / ABI 1 / envelope 123 / journal 155 / 231 exports. GCC Release -O1 -DNDEBUG.

Completed 13 exact-name CTest executions (including one isolated retry after an OOM-associated subprocess kill): 107 new distinct passing cases and 0 failed/incomplete cases. Prior 283 passes are retained from v3d.94/95, not counted as fresh. 0 executable groups remain pending. See the archived JUnit, build logs, executable hashes, and verified evidence summary. Interrupted execution is not credited. The original killed maximum-world scan testcase is preserved; its isolated retry passed with the unchanged executable. The cgroup OOM record is archived. The interrupted compilation was restarted successfully. No unresolved behavioral failure.

The native ABI, 296 replay paths, 30,000 ticks, 100 checkpoint cycles, collapse fault sweeps and scan/landing latency remain retained prior evidence. The memory review distinguishes scalar new allocation traffic from total live memory. Windows/MSVC and licensed Unity were not executed in this Linux environment; script version metadata updated only. Formal closure is not claimed.

Continue with `bash validation/stage396/qualify-remaining-linux.sh --jobs 2` and the Windows qualification script. Keep production frozen unless an actual behavioral regression is established.
