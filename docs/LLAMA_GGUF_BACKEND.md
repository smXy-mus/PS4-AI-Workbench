# GGUF backend implementation notes

## Current implementation

`src/ai/workbench_llama_backend.cpp` implements the `WbModelBackendOps` contract with the pinned llama.cpp C API (`7bbd213072979b31829186d401fdfd8bd917e655`). The runtime is CPU-only and loads only local GGUF files.

Implemented pieces:

- GGUF header validation and conservative memory preflight.
- Model loading on a worker thread after the Model Manager verifies the cached file size and SHA-256.
- Runtime context selection: Qwen general model uses 2,048 tokens; DeepSeek coding model uses 1,024 tokens. Thread count remains four.
- Embedded chat-template formatting, tokenization, batched prompt evaluation, greedy sampling, bounded output polling, cancellation, and unload/join.
- Model Manager downloads the selected catalog model into `/data/ai-workbench/models/`; weights are not embedded in the PKG.
- The app routes GGUF turns through the existing bounded `WbAgentSession` loop.

## Local tool-call adapter

The pinned llama.cpp C chat-template API does not expose the same native tool-call interface used by the Garlic OpenAI-compatible bridge. The Workbench therefore uses a strict local JSON envelope:

- Normal answer: `{"answer":"..."}`
- One tool call: `{"tool_call":{"name":"...","arguments":{...}}}`

`wb_agent_parse_local_reply()` validates this envelope and converts it into the existing `WbAgentReply` representation. `WbAgentSession` then dispatches the call through the allowlisted Workspace tools and appends the result for the next inference round.

Safety and resource bounds:

- One tool call per model response; at most eight agent rounds.
- Tool dispatch runs synchronously on the Workbench/main thread, not on the llama generation worker.
- File reads are requested with a 2,048-byte limit; search requests are limited to five matches and listings to twenty entries.
- Tool result output is capped at 16 KiB. Oversized results fail closed rather than being silently truncated.
- File modifications create reviewable proposals only. They are not applied automatically.
- Workspace contents are treated as untrusted data.
- Square-button cancellation is polled during GGUF generation and joins the inference worker before returning.

This is an application-level JSON contract, not native llama.cpp tool calling. If a model emits Markdown, malformed JSON, multiple tool calls, or an invalid tool name, parsing or allowlist validation fails and no tool is executed. Actual Qwen/DeepSeek compliance with this format still needs a real-model test.

## Memory admission

The conservative preflight rule is:

`file_size + 512 MiB runtime reserve + (context_tokens × 512 KiB)`

The default admission budget is 5 GiB. After model loading, the backend estimates KV-cache size from model layer/head dimensions and checks the estimate plus the 512 MiB reserve before allocating the context.

This is a guardrail, not a measured PS4 memory guarantee. It does not replace peak-RSS, fragmentation, stability, or repeated-load measurements on the target console. Do not raise the budget without device measurements.

## Build and verification

- `scripts/build_llama_host.sh` and the host proof workflow build the pinned CPU runtime on Linux.
- `scripts/build_llama_ps4.sh` cross-compiles the backend and its static llama.cpp/ggml dependencies for the OpenOrbis sysroot.
- The PS4 package workflow links those archives into the Garlic test-title ELF, creates the PKG, then produces a ZIP with documentation and `SHA256SUMS`.
- OpenOrbis `PkgTool.Core` on Ubuntu 24.04 requires the `libssl1.1` compatibility runtime installed by the package workflow.

A successful host build, cross-build, or PKG build does not prove that a real GGUF loads or generates on PS4. No physical-console launch or inference test has been completed. Firmware 14.05 compatibility, model memory, token speed, mouse/keyboard behaviour, and cancellation under real inference remain unverified.

## Current limitations

- No real Qwen or DeepSeek GGUF has yet been loaded by this backend in CI or on the console.
- No measured PS4 peak memory, tokens/sec, thermal, or long-run stability data.
- The active GGUF model cannot yet be switched without restarting the app.
- Tool calling depends on the model following the strict JSON envelope; it is not a native function-calling decoder.
- File reads and tool results are deliberately small to fit the current context and memory budget.
- A generated PKG is a separate test-title package, not proof of beta readiness.

