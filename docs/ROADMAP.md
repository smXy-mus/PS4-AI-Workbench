# Roadmap

## Phase 0 — Repository and runtime baseline
- [x] Create project repository and document product scope.
- [x] Select Garlic LLM 1.23 and Ternary Bonsai 2.5 27B.
- [x] Pin upstream source and add reproducible checkout scripts.
- [x] Inspect upstream build, API, engine, UI, and main-loop integration points.
- [x] Host CI checks the overlay against the pinned Garlic UI header and main-loop source.
- [ ] Compile integrated PS4 target with OpenOrbis.
- [ ] Confirm firmware 14.05 launch and 27B memory feasibility.

## Phase 1 — Workspace core
- [x] Portable C/C++ workspace path sandbox, directory listing, and bounded text reads.
- [x] Conflict-checked atomic text replacement with private backup.
- [ ] Workspace root picker and configurable root.
- [ ] Text encoding and line-ending preservation.
- [ ] File-format registry and binary detection.
- [ ] Staged create/update/delete proposals.
- [ ] Operation journal, backup browsing, and rollback.

## Phase 2 — Garlic 27B integration
- [x] Define restricted OpenAI-compatible tool catalog.
- [x] Add pinned-source overlay for workspace module.
- [ ] Implement and test Garlic tool-call dispatcher.
- [ ] Implement context budgeting, busy handling, cancellation, and error recovery.
- [ ] Verify multi-step tool calling on the 27B.

## Phase 3 — Workbench UI
- [x] Native explorer screen using Garlic's existing renderer.
- [x] DualShock 4 navigation and empty-file creation.
- [x] Bounded text-file preview.
- [x] Single-file text editor using Garlic's keyboard.
- [x] Atomic save with backup and stale-source conflict check.
- [x] One-step undo/redo for the last saved text edit, with a backup per operation.
- [ ] Tabs and search.
- [ ] AI task composer and selected-file context.
- [ ] Diff review with per-file accept/reject.
- [ ] History, rollback, and export screens.
- [ ] Keyboard/mouse acceptance test.

## Phase 4 — Format adapters
- [ ] Native text formats.
- [ ] PDF text extraction.
- [ ] DOCX/XLSX/PPTX extraction and safe output generation.
- [ ] ZIP listing and traversal-safe extraction.
- [ ] Image metadata and optional vision integration.
- [ ] Audio/video metadata and optional transcription path.

## Phase 5 — Packaging and validation
- [ ] Reproducible integrated PKG build.
- [ ] Install and launch test on PS4 Slim.
- [ ] Confirm 14.05 behavior; do not infer from nearby firmware versions.
- [ ] 27B memory, context, and stability test.
- [ ] Controller-only and keyboard/mouse acceptance tests.
- [ ] Stress test large directories and files.
- [ ] Verify backups, rollback, and export.
- [ ] Publish source, notices, build steps, and known limitations.

## Release gate

A release is not complete until the integrated PKG has been built from committed source, installed, launched, and tested on actual hardware. Firmware support and model capabilities must be listed only for versions and configurations actually verified.
