# RBX-001: local Roblox gateway feasibility

**RBX-002:** Optional persistent protocol v2 is documented in [RBX-002](RBX-002.md). The v1 routes documented below remain volatile and compatible.

**Scope:** native C++17 executable linked to the existing FortressEngine shared library, with no changes to the engine, headers, native save format, C ABI, managed bindings or Unity. This is a development adapter, not an Internet-facing multiplayer service.

## Build / run

From the repository root (CMake 3.20+, C++17 compiler):

```sh
cmake -S . -B build-rbx -DBUILD_TESTING=OFF -DFORTRESS_BUILD_ROBLOX_GATEWAY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-rbx --target FortressRobloxGateway --parallel 1
export FORTRESS_GATEWAY_TOKEN="$(python3 -c 'import secrets; print(secrets.token_hex(32))')"
./build-rbx/FortressRobloxGateway 8765
```

On Windows, from a Visual Studio development PowerShell:

```powershell
cmake -S . -B build-rbx -G "Visual Studio 17 2022" -A x64 -DBUILD_TESTING=OFF -DFORTRESS_BUILD_ROBLOX_GATEWAY=ON "-DCMAKE_CXX_FLAGS_RELEASE=/O1 /DNDEBUG /MD /bigobj"
cmake --build build-rbx --config Release --target FortressRobloxGateway --parallel 1
$env:FORTRESS_GATEWAY_TOKEN = python -c "import secrets; print(secrets.token_hex(32))"
.\build-rbx\Release\FortressRobloxGateway.exe 8765
```

Keep the correct shared library beside the executable. The gateway binds only IPv4 loopback (127.0.0.1), requires a nonempty operator-generated token of 16–128 printable non-space ASCII characters, and accepts HTTP/1.1 requests with a literal loopback Host and `Authorization: Bearer TOKEN`. Use the same token in a local client; never commit it. Stop with Ctrl-C. All sessions are volatile and lost on process exit. There is no remote bind option, TLS, player authentication, background tick loop, persistence service or production deployment mode.

## Protocol 1

Requests with bodies use Content-Type application/json. Input arrays accept only nonnegative decimal integers; no JSON objects, strings, decimals, exponent notation, implicit coercion or arbitrary commands. Responses are JSON except checkpoint bytes. All coordinates and indices are **zero-based**. All calls are serialized on one gateway thread; native world handles never cross threads.

| Method / path | Body | Reply |
| --- | --- | --- |
| GET /v1/health | — | protocol, native ABI and feature versions |
| POST /v1/worlds | [width,height,levels,dwarves,seed,profile] | 201, id and initial state |
| GET /v1/worlds/{id}/state | — | sequence, tick, faulted, config, stats, revisions, entities |
| POST /v1/worlds/{id}/commands | [expectedSequence, [[kind,a,b,c], ...]] | sequence, tick, faulted, executed, results |
| POST /v1/worlds/{id}/step | [expectedSequence,ticks] | sequence, tick, faulted, native_status |
| GET /v1/worlds/{id}/chunk/{cx}/{cy}/{cz}/{knownRevision} | — | sequence, tick, faulted, revision, changed, tiles if changed |
| GET /v1/worlds/{id}/checkpoint | — | exact opaque native checkpoint bytes |
| GET /v1/worlds/{id}/journal | — | sequence, tick, faulted, commands |
| DELETE /v1/worlds/{id} | — | deleted |

Allowed native command IDs:
1 mine designation; 2 set stairs; 3 queue production (a=recipe 0–2, b=quantity 1–1000, c=0); 5 remove stairs; 6 place wall. Coordinate commands use a=x,b=y,c=z. These are basic legacy commands, **not** the complete construction scheduler.

World profiles: 0 native legacy; 1 geological. Limits: four sessions, 131,072 cells per session, 128 workers, 64 commands per batch, 32 ticks per step, one million completed ticks, 4,096 journal records and 32 MiB checkpoint output. Native dimension limits still apply. Max request headers/body 8 KiB each, one request per TCP connection, five-second read deadline. No transfer encoding, pipelining, duplicate headers or Expect. Native processing is synchronous and does not have a hard wall-clock deadline.

### Read contracts
- config = [width,height,levels,dwarves,seed,profile]
- stats = [food,drink,stone,iron_ore,coal,iron_bar,pickaxe,raw_meat,meals,pending]
- entities = [[id,x,y,z,health,activity], ...] (whole resident list, not an entity delta)
- revisions = array of **decimal strings** (preserves uint64 precision); native order (cz*ny+cy)*nx+cx.
- chunk knownRevision is `none` for a fresh read; otherwise the exact prior decimal revision. A changed chunk returns 4,096 DFTile rows ordered by (z*16+y)*16+x, each [material,hardness,water,temperature,ore,designation,stairs]. Clip edge padding to config. Cache only within the same gateway process/session. Reconcile sequence across state/chunk reads before publishing an observed frame; no snapshot transaction spans requests.
- journal commands = [[tick,kind,a,b,c], ...] native ordered records. Obtain the initial checkpoint **before** issuing any commands; it is the replay baseline. This adapter does not import checkpoints or persist journals.

### Mutating requests and recovery
Each valid mutation requires the current sequence; it consumes the sequence before entering native code, including a semantically rejected command batch. Malformed inputs are validated before any native mutation. A normal native rejection (-1/-2) is reported per command while remaining commands execute in order; **batches are deliberately not atomic**. On internal errors or failed stepping, the session is marked faulted, subsequent mutations reject, and reads/deletion remain available for diagnosis. A multi-tick native step can retain a successfully committed prefix. Status 409 means stale sequence, faulted session or exhausted sequence. On a lost response, read state/journal before deciding what to do; there is no general exactly-once retry or idempotent create/delete. A failed create response can leave a volatile session; stop the process to clear it. Check both HTTP and native status fields.

## Studio connection probe (manual gate)

Roblox Studio plugin code can request localhost through HttpService with the user's permission. Install `studio/GatewayClient.luau` as a ModuleScript in a **local Studio plugin** (do not deploy to ReplicatedStorage or a published game). Supply the gateway token from the local operator at runtime to `GatewayClient.new(token, 8765)`, then invoke `GatewayClient.probe(client)` from a plugin button callback. The probe checks version, creates a populated world, designates a mine, steps four ticks, checks changed/unchanged chunks, and deletes the world. Grant the plugin permission to access the loopback URL if prompted. It returns a table with passed, abi, feature, tick. Use an ephemeral token and do not print or store it.

This is a source-level Studio probe only. No Studio execution is claimed. Published Roblox servers cannot access your PC's loopback endpoint; later milestones need a separate hardened authenticated HTTPS service and independently qualified deployment.

## Qualification

```sh
python3 integrations/roblox/tests/qualify.py --gateway build-rbx/FortressRobloxGateway --library build-rbx/libFortressEngine.so
```

For Windows use `--gateway build-rbx/Release/FortressRobloxGateway.exe --library build-rbx/Release/FortressEngine.dll`. The optional gateway CMake target registers the same test when BUILD_TESTING is ON. CI workflow `rbx001-gateway.yml` builds the linked executable on GCC/Linux and MSVC/Windows.

Local qualification on parent 3be42d4e8fd0c84739fc708002ed86697a429f0a, GCC 14.2, -O1 -DNDEBUG: clean gateway strict-warning compile, 116 real HTTP requests, 320 stepped ticks, six native records, 172272-byte exact canonical checkpoint equality against direct invocation and replay, all 8 chunks checked at three stages (including padded edges), malformed/unauthorized/stale requests, independent sessions and lifecycle gates. Existing linked replay and persistence executables also passed. First Linux CMake CI passed; first MSVC CI exposed the Windows SDK max macro collision. The portability correction defines NOMINMAX before Winsock2 and uses _dupenv_s for the Windows token read. Corrected GCC and MSVC CI passed on commit 1d83a904 (workflow 50940912328); licensed Studio execution remains pending; no full native/Unity regression is claimed.

## Next target

RBX-002: session ownership, explicit load/recovery, idempotent mutation receipts, cross-session limits and coherent batched state/delta snapshots. Production HTTPS transport and Roblox server authorization remain later qualification targets.
