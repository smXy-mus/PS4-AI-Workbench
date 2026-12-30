# PS4 native inference integration findings

Status: source audit plus build-integrated adapter. The pinned overlay already
contains an in-process Workbench-to-Garlic transport. Its code compiles in the
current PS4 test-title workflow; live inference on the physical console remains
unverified.

## Pinned baseline

- Upstream: `leonardo-alegria/garlic-llm`
- Revision: `6b7dee70698a2dd21d0e9509316a23bff6e1557c` (the revision pinned by
  `scripts/build_beta_pkg.sh`)
- The 27B app is built with `build_chat.py --27b`; `--test` gives it a
  separate test title so it does not replace the installed Garlic app.
- A normal build keeps weights outside the PKG. The 27B runtime expects
  `bonsai-2.5-27b-t1.bin` (about 5.64 GiB) and its matching
  `chat/assets_27b/model.idx` metadata. The 27B application also uses the
  ASR model files when dictation is requested.
- Garlic converts/loads its own model formats. A Qwen/DeepSeek GGUF is not a
  drop-in replacement for a Garlic `.bin` file.

## Native engine surface found in source

The pinned `chat/engine.h` exposes the core lifecycle and token-step calls:

- `engine_init(Engine*, assets_dir, progress, user)`
- `engine_run(Engine*, tokens, n, pos0, temperature, seed, next)`
- `engine_reset(Engine*)`
- `engine_token_of(...)` and the tokenizer implementation in
  `chat/tokenizer.c/.h`
- state/cache helpers for conversation persistence and bounded context.

The existing application owns an `Engine` instance in `chat/main.c`, loads
it during startup, and advances it from the main loop. The Workbench overlay
already patches `chat/api.h`, `chat/api.c`, and `chat/api_run.inc` to add
`api_local_complete()`: it creates an in-memory `ApiJob`, sends output to a
bounded local sink, and reuses Garlic's prompt builder and generation path.
`wb_run_local_agent_task()` calls that bridge synchronously on the model-owning
main thread. `API_LOCAL_FD` is a sentinel, not a socket; the local path does not
enable the LAN API, open a listener, or use HTTP.

## Next engineering gates

1. Keep the current same-process adapter; do not replace it with HTTP, a
   loopback socket, or a second inference runtime.
2. Run the new static bridge-contract test in CI alongside the portable C
   tests. It verifies sentinel-FD routing, sink framing, cancellation hooks,
   and the synchronous stack-owned `ApiJob` lifetime.
3. Add runtime-level tests around output overflow, malformed request handling,
   cancellation during prompt ingestion and token generation, and repeated
   sequential turns.
4. Keep the model-owning main thread as the sole inference owner. The current
   synchronous call prevents races with chat/model switching but can block
   some input while the model is running; test the cancel path carefully.
5. Keep workspace tools deterministic and permission-gated. Tool output is
   untrusted input; proposals must be reviewed before any file is applied.
6. Build the test-title PKG with OpenOrbis, then verify app launch, model load,
   one ordinary completion, one tool round, cancellation, repeated turns,
   keyboard/mouse/DS4 input, and offline operation on the target PS4.

## What this changes about the Qwen/llama.cpp spike

The Linux llama.cpp CLI build remains a useful host portability experiment,
but it is not a PS4 runtime and must not be described as one. A CPU-only
llama.cpp port would add a second inference implementation and a substantial
memory/performance risk on the PS4 Slim. The existing overlay already routes
agent requests through Garlic's resident model in-process; the next PS4-facing
work is to harden and validate that bridge rather than build another runtime.

This does **not** mean that Qwen3-4B GGUF or DeepSeek-Coder GGUF can be loaded
by Garlic. They remain separate model/runtime experiments unless a compatible
conversion and engine implementation is demonstrated.

## Explicitly unverified

- The in-process bridge is covered by static contract checks and target
  package compilation, but has not yet been exercised on the physical PS4.
- Cancellation and sequential-session behavior still need on-console tests;
  static checks cannot prove that button input remains responsive in practice.
- No PS4 test has been run for the downloader, model loading, or live
  Workbench inference.
- No standalone 27B weight URL/checksum is wired into the Workbench downloader.
- No claim is made that the current test PKG is a usable Workbench beta.
