# Roadmap

## Phase 0 — Repository and runtime baseline
- [x] Create project repository and document product scope.
- [x] Select Garlic LLM 1.23 and Ternary Bonsai 2.5 27B.
- [x] Pin upstream source and add reproducible checkout/overlay scripts.
- [x] Inspect upstream build, API, engine, UI, and main-loop integration points.
- [x] Host CI stages the overlay twice and checks idempotence against pinned Garlic.
- [x] Compile the integrated 27B test-title PKG with OpenOrbis/PkgTool in GitHub Actions.
- [ ] Confirm firmware 14.05 launch and 27B memory feasibility on the target console.

## Phase 1 — Workspace core
- [x] Portable C/C++ workspace path sandbox, directory listing, and bounded text reads.
- [x] Conflict-checked atomic text replacement with private backup.
- [x] Bounded create/update proposal queue with captured originals and staged content.
- [x] Explicit Apply/Discard review flow with diff display.
- [ ] Workspace root picker and configurable root.
- [ ] Text encoding and line-ending preservation.
- [ ] File-format registry and binary detection.
- [ ] Persistent operation journal, backup browsing, and rollback.

## Phase 2 — Garlic 27B integration
- [x] Define restricted OpenAI-compatible tool catalog.
- [x] Implement allowlisted listing/read/search/create-proposal/update-proposal dispatcher.
- [x] Parse bounded non-streaming completions and reject parallel tool calls.
- [x] Build bounded requests and matching assistant/tool follow-up messages.
- [x] Add callback-driven session loop with cancellation checks and an eight-request cap.
- [x] Host-test tool staging without direct workspace writes.
- [x] Connect the Workbench session to Garlic's resident model through an in-process memory sink; no HTTP listener, socket, worker, or second runtime.
- [x] Add CI static contract checks for local sentinel-FD routing, sink framing, stack-owned request lifetime, and cancellation hooks.
- [x] Run tool dispatch on the model-owning main thread; proposal storage is never accessed from a worker.
- [x] Connect task input, Garlic generation progress rendering, Circle cancellation, and final-answer preview.
- [x] Reuse Garlic's native context budgeting and error responses; bound requests, results, and the eight-round agent loop.
- [ ] Verify multi-step tool calling on the 27B with actual weights on device.

## Phase 3 — Workbench UI
- [x] Add a general assistant home/chat view independent of the file explorer, with model-only turns when no workspace is open.
- [x] Add direct assistant/workspace switching and mouse activation on the home screen.
- [ ] Add task categories for general help, writing, reasoning, code, and optional workspace tasks.
- [ ] Add persistent local conversation history and resume/delete/export controls.
- [x] Native explorer screen using Garlic's existing renderer.
- [x] DualShock 4 navigation and empty-file creation.
- [x] USB keyboard navigation, filtering, and workspace-relative quick-open.
- [x] USB mouse pointer, wheel navigation, selection, open, and review actions.
- [x] Bounded text-file preview and manual editing through Garlic's keyboard.
- [x] Atomic save with backup and stale-source conflict check.
- [x] One-step undo/redo for the last saved text edit, with a backup per operation.
- [x] Proposal review with diff and explicit Apply/Discard confirmation.
- [x] Ctrl+Enter task composer and bounded selected-file context injection.
- [x] Final answer preview and pending-proposal review entry point.
- [ ] Per-file progress/status for longer multi-file tasks.
- [ ] Tabs, full source-editor key handling, and search.
- [ ] History, rollback, and export screens.
- [ ] Full keyboard/mouse acceptance test on PS4.

## Phase 4 — Format adapters
- [ ] Native text formats with encoding/newline preservation.
- [ ] PDF text extraction.
- [ ] DOCX/XLSX/PPTX extraction and safe output generation.
- [ ] ZIP listing and traversal-safe extraction.
- [ ] Image metadata and optional vision integration.
- [ ] Audio/video metadata and optional transcription path.

## Phase 5 — Beta packaging and validation
- [x] Reproducible integrated test-title PKG build from committed source in GitHub Actions.
- [ ] Install and launch test on PS4 Slim.
- [ ] Confirm 14.05 behavior; do not infer from nearby firmware versions.
- [ ] 27B memory, context, and long-session stability test.
- [ ] Controller-only and keyboard/mouse acceptance tests.
- [ ] Stress test large directories, malformed inputs, and maximum-size files.
- [ ] Verify backups, conflict handling, proposal apply/discard, and recovery.
- [ ] Publish source, notices, build steps, and known limitations.

## Offline-first release gate

A release cannot be called local-first unless general chat works with no workspace selected while the console is disconnected from the internet, no external requests are observed, and the same-process Garlic adapter is active. File-edit functionality alone does not satisfy the product requirement.

## Beta release gate

A beta is ready only when the live agent loop and task UI are connected, the integrated PKG builds reproducibly, and a tester can install and launch it on actual PS4 hardware. The first beta may restrict editing to supported text files; unsupported formats must be clearly identified rather than silently mishandled. Firmware and model capabilities must be listed only for configurations actually verified.


## GGUF runtime investigation (separate from Garlic baseline)
- [x] Pin llama.cpp revision 7bbd213072979b31829186d401fdfd8bd917e655 and build a Linux CPU CLI proof.
- [x] Define backend-neutral model lifecycle interface and fake-backend tests.
- [x] Add a first CPU-only llama.cpp backend source with GGUF signature validation, chat-template formatting, tokenization, batched prompt evaluation, generation, output polling, cancellation, and unload.
- [x] Add optional CMake target and CI step to compile the adapter against the pinned source (result still pending).
- [ ] Verify the adapter builds and links on the Linux host.
- [ ] Add tool-call serialization/dispatch to the GGUF chat template path.
- [ ] Cross-compile llama.cpp and the adapter for PS4/OpenOrbis.
- [ ] Connect model selection/loading and chat UI without loading Garlic and GGUF models simultaneously.
- [ ] Measure actual model load, peak memory, tokens/sec, cancellation, and stability on PS4 Slim.
- [ ] Integrate the GGUF backend only after host and device gates pass; preserve the Garlic baseline until then.

See [Qwen Coder backend feasibility spike](QWEN_CODER_BACKEND_SPIKE.md). This investigation does not imply that GGUF loads in Garlic or that llama.cpp currently runs on PS4.
