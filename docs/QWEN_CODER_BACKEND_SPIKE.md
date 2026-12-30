# Qwen Coder backend feasibility spike (PS4 Slim)

## Goal

Evaluate fully local, offline GGUF inference for PS4 AI Workbench without putting model weights in Git. The original Qwen2.5-Coder-3B candidate has been superseded by the two-profile plan in [LOCAL_MODEL_CATALOG.md](LOCAL_MODEL_CATALOG.md): Qwen3-4B-Instruct-2507 as the general assistant and DeepSeek-Coder-6.7B-Instruct as the coding-specialist comparison. This remains a feasibility target, not a claim that either model already runs on PS4.

The intended user experience remains the existing Workbench: general assistant chat plus repository/file tools, explicit review before edits, DualShock 4, keyboard, and mouse. The model is a coding specialist; deterministic Workbench tools remain responsible for file search, bounded reads, patch staging, validation, and safe application.

## Important architecture decision

The current `workbench-gui` baseline is tightly integrated with Garlic LLM 1.23 and its Bonsai-specific converted weights / PS4 GPU inference path. Qwen GGUF weights are **not** loadable by Garlic. Renaming a GGUF file or placing it in Garlic's model directory cannot work.

A Qwen path therefore requires a different inference backend. Do not run two model runtimes simultaneously on the 8 GB console. Keep the existing Garlic integration intact as the known baseline while this spike is developed on its own branch. Only replace the Garlic inference layer after a Qwen runtime has passed the build, memory, and device gates below.

## Candidate model

### Current candidates

The active model choice is now documented in [LOCAL_MODEL_CATALOG.md](LOCAL_MODEL_CATALOG.md):

- **Qwen3-4B-Instruct-2507 Q4_K_M** — primary general assistant and coding-capable model; initial test context 4K.
- **DeepSeek-Coder-6.7B-Instruct Q4_K_M** — coding-specialist comparison; initial test context 4K and a higher memory-risk profile.

The earlier Qwen2.5-Coder-3B candidate is no longer the primary target. Keep it out of the default model picker unless a later benchmark establishes a clear reason to retain it.

Do not choose a model by parameter count alone. Record the exact repository revision, filename, quantization, file size, SHA-256, and applicable model license before accepting any artifact. Do not commit weights to this repository.

## Pinned host build

- llama.cpp source revision: `ggml-org/llama.cpp@7bbd213072979b31829186d401fdfd8bd917e655`.
- Added `.github/workflows/llama-host-proof.yml` and `scripts/build_llama_host.sh` for a repeatable Linux CPU-only build. Added `scripts/run_qwen_host_smoke.sh` to record the exact model byte count/SHA-256 and run a short 2K-context prompt against a locally supplied GGUF.
- GitHub Actions run `52562025909` completed successfully: CMake configuration, `llama-cli` compilation, and `llama-cli --version` verification all passed on Ubuntu 24.04.
- The successful CI run proves the pinned CLI target builds on the Linux host; it does **not** yet prove GGUF loading or inference. The host configuration explicitly disables native tuning and x86-specific SSE4.2/AVX/AVX2/BMI2/FMA/F16C paths, plus optional accelerator backends and LLAMAFILE. This is a conservative portability build, not a tuned PS4 configuration.
- The CLI target requires llama.cpp's server implementation in this pinned revision, so the build enables that dependency while building only `llama-cli`.
- This proves only that the pinned upstream source can be built on Linux. It does not prove FreeBSD/Orbis compatibility or model inference on PS4.

## Runtime feasibility

For GGUF candidates, a **CPU-only llama.cpp port** to OpenOrbis/PS4 remains an unproven, separate experiment. It is no longer the preferred route for the current PS4 beta: the pinned Garlic application already provides a native GPU inference engine and the Workbench overlay has an in-process adapter to its resident model. Do not confuse that working integration path with GGUF support. A Qwen/DeepSeek GGUF still requires its own runtime and cannot be loaded by Garlic's custom model loader. If the GGUF port is resumed, it must be audited for:

- PS4/FreeBSD-compatible system calls and threading;
- compiler and linker support in the pinned OpenOrbis toolchain;
- x86-64 Jaguar CPU feature availability (do not assume AVX2);
- GGUF mmap / file I/O behavior and large-file support;
- memory allocation limits, alignment, and fragmentation;
- tokenizer and chat-template compatibility;
- deterministic cancellation and bounded output buffers.

Do not enable a GPU backend in the first spike. First establish a correct CPU-only build and a minimal inference test. GPU acceleration is a separate later investigation.

## Memory budget and admission policy

The console has 8 GB of shared system memory; that is not an 8 GB model budget. The operating system, title, graphics buffers, UI, allocator overhead, model tensors, KV cache, and temporary compute buffers all compete for it.

The model loader must report, before loading:

1. model file size;
2. estimated tensor memory;
3. KV-cache estimate for the selected context and cache types;
4. runtime / compute-buffer estimate;
5. configured safety reserve.

Reject loading when the estimate exceeds a conservative configurable title budget. Never silently reduce the system reserve. Start with a short context (for example 2K tokens) and benchmark 2K, 4K, and 8K separately; do not promise those context sizes until measured. Capture peak resident memory and whether the console remains responsive.

No fixed PS4 process-memory ceiling is assumed in this document. Measure the actual target configuration and record it.

## Integration boundary

**Current PS4 integration status:** `scripts/patch_garlic_main.py` adds `api_local_complete()` to Garlic's existing API job path. The Workbench agent calls it synchronously on Garlic's model-owning main thread. The local response sink uses an in-memory sentinel descriptor (`API_LOCAL_FD`), not HTTP, a socket, a LAN listener, or a second runtime. This reuses Garlic's prompt builder and generation loop. The code is included in the PS4 test-title build; physical-console generation/cancellation tests are still outstanding. See [PS4_NATIVE_ENGINE_INTEGRATION.md](PS4_NATIVE_ENGINE_INTEGRATION.md).

Preserve the existing Workbench modules:

- workspace sandbox and bounded file operations;
- allowlisted tool catalog and agent protocol;
- staged proposals, diff review, backups, and explicit apply/discard;
- chat UI and input handling for DualShock 4 / keyboard / mouse.

Introduce a narrow backend interface with operations equivalent to:

- initialize(model_path, runtime_options);
- get_model_info();
- begin_completion(messages, tools, limits);
- poll_completion();
- cancel_completion();
- shutdown();

The backend owns model memory and inference-thread rules. UI and workspace code must not call llama.cpp internals directly. Keep model-only chat available with all workspace tools disabled. The agent loop remains bounded; model-generated edits are proposals, never direct filesystem writes.

The backend must work with the console disconnected from the internet. No cloud fallback, PC companion, LAN model server, or external API is permitted for ordinary use.

## Phased implementation gates

### Gate 0 — Artifact and licence
- [ ] Select an official/authorized Qwen2.5-Coder-3B-Instruct GGUF artifact.
- [ ] Record exact revision, quantization, byte size, SHA-256, and licence.
- [ ] Confirm redistribution terms before packaging any weights. Keep weights external by default.

### Gate 1 — Host proof
- [x] Build a pinned llama.cpp revision on Linux with CPU-only settings (CI run `52562025909`).
- [ ] Load the exact GGUF and run a deterministic short coding prompt with `bash scripts/run_qwen_host_smoke.sh /path/to/model.gguf`.
- [ ] Verify chat template, stop tokens, context accounting, cancellation, and tool-call serialization.
- [ ] Measure peak RSS at 2K / 4K / 8K contexts.
- [ ] Add a small backend adapter with host tests; do not alter the existing Garlic adapter yet.

### Gate 2 — PS4 cross-build
- [ ] Create a reproducible OpenOrbis cross-build configuration.
- [ ] Disable unsupported CPU instruction sets and optional backends.
- [ ] Resolve FreeBSD/PS4 portability issues without weakening memory bounds.
- [ ] Produce a minimal test ELF/PKG with no model weights.
- [ ] Confirm the binary links against the intended system/runtime libraries.

### Gate 3 — Console smoke test
- [ ] Launch on the target PS4 Slim configuration.
- [ ] Load the 3B Q4 model from external storage.
- [ ] Record load time, peak memory, tokens/sec, context size, thermals, and crash logs.
- [ ] Test cancellation and repeated prompts.
- [ ] Confirm the console remains responsive and the model can be unloaded cleanly.

### Gate 4 — Workbench integration
- [ ] Connect the Qwen backend through the backend interface.
- [ ] Test general chat with no workspace selected.
- [ ] Test read/search tool calls, staged edits, diff review, apply/discard, and final answer.
- [ ] Verify DualShock 4, keyboard, and mouse workflows.
- [ ] Run offline acceptance tests with network disconnected.

### Gate 5 — Replacement decision
Only after Gates 0–4 pass may the Qwen branch replace the Garlic inference path. Until then, `workbench-gui` remains the preserved baseline. Do not describe the Qwen branch as beta-ready or claim PS4 support.

## First implementation slice

The backend-neutral interface and fake backend tests remain in place. An initial src/ai/workbench_llama_backend.cpp implementation now binds that contract to the pinned llama.cpp C API: it validates a local GGUF header, applies the model-provided chat template, tokenizes messages, evaluates prompt batches, generates tokens on a worker thread, streams bounded output through poll, supports cancellation via llama's abort callback, and frees model/context state. It is CPU-only and exposes chat/cancellation capabilities only; non-empty tool definitions are rejected rather than silently ignored.

The backend defaults to a 2K context and four CPU threads. It performs a conservative preflight estimate before model loading and a model/KV-cache estimate before context allocation. These estimates are admission guards, not measured PS4 memory use. The Qwen 4B profile is the first intended device candidate; the 6.7B profile may be rejected by the default memory guard. Runtime options are not configurable yet.

An optional LLAMA_CPP_SOURCE_DIR CMake target and a pinned-source CI compile step were added. The adapter has not yet been shown to compile successfully in CI, and it has not been cross-compiled for PS4 or run against a real GGUF. The Model Manager does not select this backend yet; Garlic remains the active runtime in the packaged application.

## Non-goals

- No model weights in Git or in CI artifacts.
- No cloud inference or remote model server.
- No second model loaded alongside Garlic on PS4.
- No unrestricted shell or arbitrary process execution exposed to the model.
- No claim that Qwen is faster or better than Bonsai on PS4 before device measurements.

## Backend contract progress

The first backend-neutral contract slice is now present in `src/ai/workbench_model_backend.h/.c`:

- lifecycle wrappers for initialize, model-info query, completion begin/poll, cancellation, and shutdown;
- explicit state checks prevent overlapping requests and polling after completion;
- model metadata includes file size, estimated runtime memory, context length, and capability flags;
- the contract keeps runtime ownership behind callbacks and does not expose llama.cpp or Garlic internals to UI/workspace code;
- fake-backend tests cover successful and failed initialization, metadata callback errors, defensive metadata/output termination, pending/completed output, invalid poll states, begin failures, retryable cancellation failures, callback poll errors, and shutdown cleanup.

This is an interface and lifecycle test only. It is **not** a Qwen runtime, GGUF loader, llama.cpp integration, PS4 cross-build, or console proof. Garlic remains unchanged.

The host CI workflow now also runs on this spike branch. The expanded backend failure-path suite passed in GitHub Actions run `52576534472` (run #371). The separate pinned llama.cpp CPU-only host workflow has passed its Linux CLI build and version check. The exact GGUF artifact, model hash, host inference, memory measurements, PS4 cross-build, and console tests remain open. The smoke runner is prepared and its shell syntax is checked in the pinned host workflow; it has not yet been run because no model artifact is present in the repository or CI.


## Current GGUF integration status (30 December 2026)

The \`qwen-coder-spike\` branch now contains the CPU-only llama.cpp backend, Model Manager download/verification/loading path, and an application-level adapter from strict local JSON replies into the existing bounded agent session. The adapter can route one allowlisted workspace tool call per model response; edits are staged as reviewable proposals, never written automatically. Square-button cancellation is polled during inference.

The model still has to follow the exact local JSON response envelope (\`{"answer":"..."}\` or \`{"tool_call":{"name":"...","arguments":{...}}}\`). This is not native llama.cpp function calling. The parser, request serialization, tool dispatcher, and cancellation path have host contract tests, but the current head's CI runs must pass before this slice is considered build-verified.

A separate test-title PKG and ZIP were successfully produced by the package workflow on commit \`7843333d062fbb6a212778c25b0a077666b1b1e5\`; that artifact predates the newest agent-loop changes and must not be treated as a package of the current branch head. The latest branch still needs a fresh PKG build after the integration changes.

No real GGUF model has been loaded by this backend on a PS4. Firmware 14.05 launch, model load, generation, tool use, cancellation, memory, and input testing remain outstanding. Do not call this beta-ready until those device gates pass.
