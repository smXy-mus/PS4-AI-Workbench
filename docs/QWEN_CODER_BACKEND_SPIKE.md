# Qwen Coder backend feasibility spike (PS4 Slim)

## Goal

Evaluate a fully local, offline coding-focused model for PS4 AI Workbench without putting model weights in Git. The first candidate is **Qwen2.5-Coder-3B-Instruct**, preferably a GGUF Q4_K_M build from an authorized source. This is a feasibility target, not a claim that it already runs on PS4.

The intended user experience remains the existing Workbench: general assistant chat plus repository/file tools, explicit review before edits, DualShock 4, keyboard, and mouse. The model is a coding specialist; deterministic Workbench tools remain responsible for file search, bounded reads, patch staging, validation, and safe application.

## Important architecture decision

The current `workbench-gui` baseline is tightly integrated with Garlic LLM 1.23 and its Bonsai-specific converted weights / PS4 GPU inference path. Qwen GGUF weights are **not** loadable by Garlic. Renaming a GGUF file or placing it in Garlic's model directory cannot work.

A Qwen path therefore requires a different inference backend. Do not run two model runtimes simultaneously on the 8 GB console. Keep the existing Garlic integration intact as the known baseline while this spike is developed on its own branch. Only replace the Garlic inference layer after a Qwen runtime has passed the build, memory, and device gates below.

## Candidate model

### Primary candidate

- Model family: Qwen2.5-Coder
- Variant: 3B Instruct
- Container: GGUF
- Initial quantization: Q4_K_M
- Official model repository: `Qwen/Qwen2.5-Coder-3B-Instruct-GGUF`.
- Exact candidate file: `qwen2.5-coder-3b-instruct-q4_k_m.gguf` (Hugging Face currently displays it as about 2.1 GB).
- Model card lists 3.09B parameters, 36 layers, GQA (16 Q heads / 2 KV heads), and a 32,768-token advertised context. We will start at 2K; the advertised maximum is not a PS4 target.
- Licence: **Qwen Research License Agreement**, not an OSI-style permissive licence. It grants use for non-commercial purposes only; commercial use requires a separate licence. Any redistribution has notice/agreement requirements. Do not package or redistribute weights until the intended use and terms are reviewed.
- Exact repository revision, byte count, and SHA-256 are still unpinned; Gate 0 remains open.
- Use: code generation, explanation, debugging, small-to-medium edits, and tool-directed repository work.

### Fallback / comparison

- Qwen2.5-Coder-1.5B-Instruct Q4: smaller fallback if 3B fails memory or speed tests.
- Qwen2.5-Coder-7B-Instruct Q4: not a first target; consider only after 3B is measured on hardware.

Do not choose a model by parameter count alone. Record the exact repository, revision, filename, quantization, file size, SHA-256, and licence before accepting any model artifact. Do not commit weights to this repository.

## Pinned host build

- llama.cpp source revision: `ggml-org/llama.cpp@7bbd213072979b31829186d401fdfd8bd917e655`.
- Added `.github/workflows/llama-host-proof.yml` and `scripts/build_llama_host.sh` for a repeatable Linux CPU-only build. Added `scripts/run_qwen_host_smoke.sh` to record the exact model byte count/SHA-256 and run a short 2K-context prompt against a locally supplied GGUF.
- GitHub Actions run `52562025909` completed successfully: CMake configuration, `llama-cli` compilation, and `llama-cli --version` verification all passed on Ubuntu 24.04.
- The successful CI run proves the pinned CLI target builds on the Linux host; it does **not** yet prove GGUF loading or inference. The host configuration explicitly disables native tuning and x86-specific SSE4.2/AVX/AVX2/BMI2/FMA/F16C paths, plus optional accelerator backends and LLAMAFILE. This is a conservative portability build, not a tuned PS4 configuration.
- The CLI target requires llama.cpp's server implementation in this pinned revision, so the build enables that dependency while building only `llama-cli`.
- This proves only that the pinned upstream source can be built on Linux. It does not prove FreeBSD/Orbis compatibility or model inference on PS4.

## Runtime feasibility

The most plausible first runtime experiment is a **CPU-only llama.cpp port** to the OpenOrbis/PS4 environment. This is not yet proven. The port must be audited for:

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

The backend-neutral interface and fake backend tests are now committed. The next proof is the pinned Linux CPU build; after that, obtain the exact model artifact metadata and run a short local inference benchmark. Do not start a full PS4 port until the exact GGUF loads correctly on the host and the OpenOrbis toolchain's compiler/runtime constraints are documented.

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
