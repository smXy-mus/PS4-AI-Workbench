# GGUF backend implementation notes

## Current implementation slice

The file src/ai/workbench_llama_backend.cpp implements the WbModelBackendOps contract using the pinned llama.cpp C API. It is deliberately separate from Garlic's native runtime.

The implementation currently provides:

- Local-file-only loading; the first four bytes must be GGUF.
- A preflight admission estimate before allocating model tensors.
- CPU-only model loading (n_gpu_layers = 0).
- A 2,048-token context and four inference threads by default.
- Model-provided chat-template lookup and formatting through llama_chat_apply_template.
- Tokenization, bounded prompt validation, chunked prompt evaluation, greedy token sampling, and token-to-piece decoding.
- A worker thread for generation, a bounded 128 KiB output queue, non-blocking polling, cancellation through llama_set_abort_callback, and deterministic unload/join.
- Model metadata reporting and an estimated model + KV-cache + runtime memory figure.

The backend advertises chat and cancellation only. It rejects non-empty tool definitions for now. It does not download models and does not modify workspace files.

## Memory admission

The current conservative preflight rule is:

file_size + 512 MiB runtime reserve + (context_tokens × 512 KiB)

with a default 5 GiB admission budget. After model loading, the backend estimates KV-cache size from the model's layer/head dimensions and checks the estimate plus a 512 MiB reserve before allocating the context.

This is a guardrail, not a measured PS4 memory guarantee. The default 2K context is intentional. The Qwen 4B artifact is the first candidate for a console test. DeepSeek Coder 6.7B may be rejected by the default budget because its estimated KV cache is substantially larger. Do not raise the budget until actual free-memory and stability measurements exist.

## Build

Host configure example:

```sh
cmake -S . -B build/workbench-llama \
  -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_TESTING=OFF \
  -DLLAMA_CPP_SOURCE_DIR="$PWD/vendor/llama.cpp"

cmake --build build/workbench-llama --target workbench_llama_backend --parallel 2
```

The source revision must be ggml-org/llama.cpp@7bbd213072979b31829186d401fdfd8bd917e655. The host workflow now configures this target and attempts to compile it. A green result is required before treating the source as build-verified.

## Known gaps

- No PS4/OpenOrbis cross-build or final-link integration yet.
- No real GGUF has been loaded by this backend in CI.
- No PS4 load, generation, cancellation, memory, or stability measurements.
- The Model Manager does not yet pass the selected model path to this backend.
- The chat UI still uses Garlic's in-process resident-model adapter.
- Tool definitions and tool-call message history are not yet supported by this backend.
- Model loading is synchronous; the UI must later run it through a safe loading state without freezing input.
- Context/thread/memory options are currently fixed defaults; runtime options are not parsed yet.

Do not describe Qwen or DeepSeek as active models until the selected GGUF is loaded by this backend and the console test gates pass.


## PS4 link smoke artifact

The PS4 cross-build now builds both `workbench_llama_backend` and the
`workbench_llama_backend_smoke` executable. The latter forces the PS4 linker
to resolve the backend's C++ runtime and the llama.cpp/ggml static-library
dependency chain; the workflow publishes it alongside the archives.

This is a link-level smoke check only. The executable is not the Garlic
application, is not a signed PS4 PKG, and does not load a real GGUF model.
A console launch and real-model inference test are still required before
calling the GGUF runtime integrated or usable.


## Model Manager activation path

The Workbench UI now owns one GGUF backend instance. In Model Manager, Cross
downloads the selected catalog entry and verifies its SHA-256; R1 loads that
verified file from `/data/ai-workbench/models/` on a worker thread. Once
loading succeeds, new Workbench chat tasks use llama.cpp CPU inference rather
than Garlic's proprietary model. The application boots directly into Workbench
and no longer requires legacy Garlic model weights or its tokenizer to reach
Model Manager.

The initial PS4 memory presets are 2048 context tokens for the smaller Qwen
general model and 1024 for the larger DeepSeek coding model. The smaller
DeepSeek context is intentional: the backend's preflight estimate includes
model bytes, a runtime reserve, and a per-token KV-cache reserve under a
5-GiB admission budget. The active model cannot yet be switched without
restarting the application.

This is a first GGUF chat path, not yet full workspace-agent parity: GGUF
tool-call dispatch is not implemented, so file read/edit proposals still use
the legacy Garlic agent path when that legacy model is available. Console
inference, cancellation, and memory behaviour still require real-device tests.
