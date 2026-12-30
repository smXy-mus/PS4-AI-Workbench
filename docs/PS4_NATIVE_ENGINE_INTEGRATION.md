# PS4 native inference integration findings

Status: source audit only. This document records what is verified in the pinned
Garlic source; it does not claim a Workbench model adapter or PS4 runtime test.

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
it during startup, and advances it from the main loop. The source also has an
OpenAI-compatible API (`chat/api.c`, `chat/api_run.inc`) that queues jobs and
runs them on that same engine between UI turns. That API is a LAN-facing
feature, not a cloud dependency, and should not be enabled as a substitute
for an in-process Workbench adapter.

## Recommended implementation order

1. Keep the current backend-neutral Workbench contract. It is a useful seam.
2. Prototype a **native Garlic adapter inside the same title/process** against
   the pinned `Engine` and tokenizer APIs. Do not launch a second runtime and
   do not route ordinary inference through a remote service.
3. Reuse the upstream prompt/template and generation behavior where possible;
   do not invent a parallel tokenization or sampling path without tests.
4. Make inference cooperative with the Garlic main loop. A Workbench request
   must not race chat, dictation, Python, model switching, or the engine's
   GPU-memory lending operations.
5. Start with text-only completion and a small context. Add tool-call
   serialization only after deterministic prompt/stop-token tests pass.
6. Keep workspace tools deterministic and permission-gated. Model output
   proposes actions; it never writes files directly.
7. Run host tests, cross-build the test-title PKG, then verify startup,
   generation, cancellation, and offline behavior on the actual PS4.

## What this changes about the Qwen/llama.cpp spike

The Linux llama.cpp CLI build remains a useful host portability experiment,
but it is not a PS4 runtime and must not be described as one. A CPU-only
llama.cpp port would add a second inference implementation and a substantial
memory/performance risk on the PS4 Slim. The next PS4-facing experiment should
therefore test whether the existing native Garlic engine can serve the
Workbench backend contract in-process.

This does **not** mean that Qwen3-4B GGUF or DeepSeek-Coder GGUF can be loaded
by Garlic. They remain separate model/runtime experiments unless a compatible
conversion and engine implementation is demonstrated.

## Explicitly unverified

- No in-process Workbench-to-Garlic adapter exists yet.
- No proof yet that the current overlay can safely access the app's static
  engine state or generation loop without changing upstream ownership.
- No PS4 test has been run for the downloader or model loading.
- No standalone 27B weight URL/checksum is wired into the Workbench downloader.
- No claim is made that the current test PKG is a usable Workbench beta.
