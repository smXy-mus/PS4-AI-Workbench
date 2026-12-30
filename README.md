# PS4 AI Workbench

A Garlic-based **offline, general-purpose local AI assistant and workbench** for **PS4 / PS4 Slim / PS4 Pro**, designed for DualShock 4 and full keyboard/mouse navigation. File editing is one capability, not the product's entire purpose.

The target model is **Ternary Bonsai 2.5 27B** in Garlic LLM's native PS4 inference runtime. Model weights are external and must never be committed to this repository.

## Local-first product requirement

After installation of the application, model, and optional local resources, ordinary assistant use must work without internet, cloud APIs, a remote key, a PC, a phone, or a companion server. The app must answer general questions and help with reasoning, writing, translation, summarization, structured text, and programming even when no workspace is selected. Optional local tools extend the assistant; they do not gate basic chat. No silent cloud fallback is allowed. See [Local-first universal assistant contract](docs/LOCAL_FIRST_ASSISTANT.md).

## Current status

**Stage: in-process resident-model agent path integrated; host tests, bridge-contract checks, and PS4 test-title package builds are running/passing in CI. Not yet a device-verified beta.**

Implemented on `qwen-coder-spike` (PR #1 targets `workbench-gui`):
- Pinned Garlic LLM 1.23 source overlay and repeatable, idempotence-checked overlay staging.
- Sandboxed workspace paths, bounded directory listing and text reads.
- Conflict-checked atomic text replacement with private backups.
- Allowlisted file tools for listing, reading, searching, and staging create/update proposals.
- Bounded proposal queue; model tool calls never write directly to workspace files.
- Unified-style diff review with explicit Apply/Discard confirmation.
- OpenAI-compatible completion parser, one-call-per-response enforcement, bounded request builder, and tool-result formatting.
- Callback-driven agent session state machine with an eight-request limit, cancellation checks, and bounded heap buffers.
- Same-process adapter that invokes Garlic's existing `api_job()` on its model-owning thread and captures the response in a bounded memory sink; no HTTP listener, socket, worker, loopback, or second model.
- Ctrl+Enter task submission, selected-file context injection, Garlic generation progress rendering, Circle cancellation, and final-answer preview.
- Standalone offline assistant home with general chat independent of an open workspace, plus Ctrl+E switching to the file explorer.
- Native explorer, bounded text preview, manual text editing, backup-protected save, and one-step undo/redo.
- DualShock 4 controls, USB keyboard shortcuts, and native USB mouse pointer/click/wheel support.
- Workspace root: `/data/workbench`.
- Model Manager UI: Ctrl+M opens pinned Qwen 4B / DeepSeek Coder 6.7B HTTPS downloads with background progress and SHA-256 verification.
- Workspace agent tools list, read (up to 64 KiB), search, and stage full-file change proposals; changes require diff review and explicit Apply.
- Initial llama.cpp GGUF backend source is now present behind an optional CMake target: local GGUF validation, CPU model/context loading, model chat-template formatting, tokenization, batched prompt evaluation, greedy generation, bounded output polling, cancellation, and unload. It is not yet cross-compiled for PS4 or connected to the Model Manager/chat UI. The current Garlic resident inference path remains unchanged.

Host CI stages the overlay twice to check idempotence, runs `scripts/test_garlic_bridge.py` against the patched Garlic sources, compiles the portable modules against host stubs/headers, and runs 12 CTest targets. A separate OpenOrbis workflow builds and validates a test-title PKG; a successful build is not a PS4 launch test.

## GGUF backend status

The first standalone CPU backend implementation is in src/ai/workbench_llama_backend.cpp, pinned to llama.cpp revision 7bbd213072979b31829186d401fdfd8bd917e655. It currently supports model-only chat with the model's embedded chat template; tool calling, model switching in the UI, asynchronous model loading, and PS4 cross-compilation are still open. The optional workbench_llama_backend CMake target and a CI compile step have been added, but no successful build result for this new adapter has been recorded yet. See docs/LLAMA_GGUF_BACKEND.md.

## Not yet beta-ready

- Conversation history is currently in-memory for the active app session; persistence, resume/delete/export controls, and a dedicated multi-turn history browser remain unfinished.
- No persistent local conversation history, resume/delete/export controls, or per-file progress/status.
- CI builds an installable test-title PKG, but no console launch/input test has been completed.
- Firmware 14.05 compatibility and 27B memory/stability remain unverified.
- Persistent proposal journal, rollback, export, tabs, large-file editing, and binary/document adapters remain future work.

## Model and runtime

- Model: **Ternary Bonsai 2.5 27B**.
- Runtime baseline: **Garlic LLM 1.23**, pinned at `6b7dee70698a2dd21d0e9509316a23bff6e1557c`.
- Garlic's OpenAI-compatible API remains optional for diagnostics only; ordinary Workbench inference uses the same-process adapter to Garlic's resident model. Target package compilation is covered by CI; actual generation and interaction on hardware remain unverified.
- Firmware 14.05 is a target for testing, not a confirmed supported version.

## Safety boundaries

- All file operations are scoped to `/data/workbench`.
- The model has no shell, arbitrary process, delete, or direct-apply tool.
- Create/update requests are staged and require explicit user review.
- Apply checks for stale source content and creates a backup before replacement.
- Binary formats are not passed to the text model as raw bytes.

## Licensing

Garlic application code is GPL-3.0. Any distributed derivative must comply with that licence and preserve required notices/source availability. The model has its own licence and attribution. Do not copy model weights into this repository.

## Development

- [Local-first universal assistant contract](docs/LOCAL_FIRST_ASSISTANT.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Garlic 27B integration](docs/GARLIC_27B_INTEGRATION.md)
- [Agent protocol and tool loop](docs/GARLIC_API_TOOL_LOOP.md)
- [Universal file workflow](docs/FILE_WORKFLOW.md)
- [Input and UX](docs/INPUT_UX.md)
- [Safety model](docs/SAFETY.md)
- [Roadmap](docs/ROADMAP.md)
- [Beta package build](docs/BUILD_BETA.md)
- [Qwen Coder backend feasibility spike](docs/QWEN_CODER_BACKEND_SPIKE.md)
