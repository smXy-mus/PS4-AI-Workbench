# Roadmap

## Phase 0 — Repository and runtime baseline
- [x] Create project repository.
- [x] Document product scope, UX, and safety model.
- [x] Select Garlic LLM 1.23 as the inference foundation.
- [x] Select Ternary Bonsai 2.5 27B as the primary model target.
- [x] Document the Garlic API tool-call contract and file workflow.
- [x] Pin Garlic 1.23 upstream revision and add reproducible checkout scripts.
- [ ] Fetch the pinned source checkout into the build workspace.
- [x] Inspect actual build inclusion points, model/API boundaries, and UI entry points.
- [ ] Confirm PS4 homebrew SDK/toolchain and reproducible build.
- [ ] Confirm firmware 14.05 launch and 27B model-load feasibility.

## Phase 1 — Workspace core
- [ ] Workspace picker.
- [x] Portable C/C++ workspace path sandbox, directory listing, and bounded text reads.
- [ ] Text encoding and line-ending preservation.
- [ ] File-format registry and binary detection.
- [ ] Staged create/update/delete proposals.
- [ ] Hashes, backups, operation journal, and rollback.
- [ ] Run host-side tests for path traversal, symlink escape, and file transactions (tests are written; CI result not yet observed).

## Phase 2 — Garlic 27B integration
- [x] Define restricted OpenAI-compatible tool catalog.
- [ ] Integrate Workbench modules into the pinned Garlic source without replacing its inference engine.
- [ ] Implement tool-call parser and dispatcher.
- [ ] Implement request/context budgeting using `/v1/models`.
- [ ] Handle busy queue, errors, streaming, and cancellation.
- [ ] Verify multi-step tool calling on the 27B.
- [ ] Verify reduced-memory and full-memory behavior on target hardware.

## Phase 3 — Workbench UI
- [ ] Workspace explorer and file picker.
- [ ] File preview and editor tabs.
- [ ] AI task composer and selected-file context.
- [ ] Diff review with per-file accept/reject.
- [ ] History and rollback screen.
- [ ] Export folder and ZIP workflow.
- [ ] DualShock 4 navigation and keyboard/mouse support.

## Phase 4 — Format adapters
- [ ] Native text formats.
- [ ] PDF text extraction.
- [ ] DOCX/XLSX/PPTX extraction and safe output generation.
- [ ] ZIP listing and traversal-safe extraction.
- [ ] Image metadata and optional vision integration.
- [ ] Audio/video metadata and optional transcription path.

## Phase 5 — Packaging and validation
- [ ] Reproducible integrated PKG build.
- [ ] Install and launch test on PS4 Slim CUH-2208B.
- [ ] Confirm 14.05 behavior; do not infer from nearby firmware versions.
- [ ] 27B memory, context, and stability test.
- [ ] Controller-only acceptance test.
- [ ] Keyboard/mouse acceptance test.
- [ ] Stress test large directories and files.
- [ ] Verify backups, rollback, and export.
- [ ] Publish source, notices, build steps, and known limitations.

## Release gate

A release is not complete until the integrated PKG has been built from committed source, installed, launched, and tested on actual hardware. Firmware support and model capabilities must be listed only for versions and configurations actually verified.
