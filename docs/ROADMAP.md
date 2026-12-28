# Roadmap

## Phase 0 — Repository and compatibility baseline
- [x] Create project repository.
- [x] Document product scope, architecture, UX, and safety model.
- [ ] Confirm PS4 homebrew SDK and reproducible toolchain.
- [ ] Confirm firmware 14.05 launch feasibility on target console.

## Phase 1 — Portable core
- [ ] Workspace path validation and directory listing.
- [ ] Safe file read/write primitives.
- [ ] Patch parser and unified diff preview.
- [ ] Backup journal and rollback.
- [ ] Host-side tests for path and patch logic.

## Phase 2 — PS4 shell
- [ ] Native homebrew entry point.
- [ ] Display and rendering backend.
- [ ] DualShock 4 input backend.
- [ ] Keyboard and mouse backend.
- [ ] Settings and input-mode switching.

## Phase 3 — Workbench UI
- [ ] Explorer and tabs.
- [ ] Editor, search, undo/redo.
- [ ] Diff review and operation history.
- [ ] Task output and diagnostics panels.

## Phase 4 — AI agent
- [ ] Provider-neutral AI interface.
- [ ] Mock provider and scripted test scenarios.
- [ ] Local Garlic API adapter after on-device verification.
- [ ] Structured multi-file edits and streamed status.
- [ ] Context selection and token budgeting.

## Phase 5 — Packaging and validation
- [ ] Reproducible PKG build.
- [ ] Install and launch test on PS4 Slim.
- [ ] Controller-only acceptance test.
- [ ] Keyboard/mouse acceptance test.
- [ ] Stress test large directory trees and source files.
- [ ] Document known limitations and release artifacts.

## Release gate

A release is not considered complete until the PKG has been built from the committed source, installed, launched, and tested on actual hardware. Firmware support must be listed only for versions actually verified.
