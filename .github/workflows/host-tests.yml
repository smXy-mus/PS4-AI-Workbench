# PS4 AI Workbench

A Garlic-based local AI file and coding workbench for **PS4 / PS4 Slim / PS4 Pro**, designed for **DualShock 4** and **keyboard + mouse**.

The primary model target is **Ternary Bonsai 2.5 27B**, running through Garlic LLM's PS4-native inference engine. Workbench adds a safe workspace, file ingestion, AI tool calls, diff review, backups, and export.

## Product direction

This project builds on the open-source Garlic LLM application rather than reimplementing its PS4 GPU inference engine. The target is one integrated application: Garlic keeps the model loaded while Workbench screens and file tools operate in the same process.

## Current status

**Stage: native explorer, bounded text preview, and backup-protected manual text editing implemented in the overlay; integrated PS4 build not yet verified.**

Implemented on branch `workbench-gui`:
- Garlic 1.23 pinned source bootstrap and additive workspace overlay.
- C99 workspace path validation, directory listing, bounded text reads, and conflict-checked atomic text replacement.
- Bounded AI proposal queue: create/update proposals capture original and proposed text plus stable hashes without touching source files; explicit discard and fixed queue limits.
- Native Workbench explorer screen rendered through Garlic's existing UI.
- OPTIONS + TRIANGLE opens/closes the explorer without replacing the normal chat controls.
- DualShock 4 navigation: Up/Down select, Cross opens, Circle goes back, Triangle closes, Square creates an empty file.
- USB keyboard navigation: arrows, Enter, Escape; Ctrl+F filters the current folder, Ctrl+P opens a workspace-relative path, Ctrl+Z/Ctrl+Y undo/redo in preview.
- Native USB mouse adapter: pointer, wheel navigation, click-to-select, double-click-to-open/edit, right-click back.
- Workspace root: `/data/workbench`.
- Bounded text preview and single-file text editing through Garlic's keyboard (up to 4095 bytes).
- One-step L1 undo / R1 redo for the last saved edit; both operations create backups and refuse stale-file writes.
- Text saves create a private backup under `.wb-backups/`, write through a temporary file, and refuse to save if the source changed since it was opened.
- CI checks the overlay against the pinned Garlic 1.23 `ui.h`, patches the real pinned `main.c` and `ui.c` twice to verify idempotence, compiles the keyboard/mouse adapters on host stubs, and tests workspace plus mouse hit-testing.

Not yet implemented or verified:
- The overlay has not yet been compiled with the OpenOrbis PS4 toolchain or launched on a console.
- Tabs, full source-editor key handling, mouse text selection/drag-resizing, AI task composer, Garlic tool-call dispatcher, diff UI, persistent proposal journal, apply/rollback, and export.
- Firmware 14.05 launch and 27B memory behavior.
- Installable PKG and on-console input acceptance.

## Primary model and runtime

- Model: **Ternary Bonsai 2.5 27B**.
- Runtime: **Garlic LLM 1.23**.
- The model weights are separate from this repository and must not be committed.
- Garlic exposes an OpenAI-compatible API with tool calling; Workbench still needs its dispatcher.
- Firmware 14.05 is a test target, not a confirmed supported version.

## Safety principles

- All paths are relative to `/data/workbench`.
- Manual text edits require the user to open the file and confirm the edited text through Garlic's keyboard.
- Manual saves are atomic, create a backup first, and compare the original bytes to prevent overwriting an externally changed file.
- The AI tool layer is not connected to writes: the model cannot silently apply changes.
- No arbitrary shell or process execution is exposed to the model.
- Binary formats require dedicated parsers; raw binary bytes are not sent as text.

## Licensing

Garlic application code is GPL-3.0. Any distributed derivative must comply with that licence and preserve required notices/source availability. The model has its own licence and attribution. Do not copy model packages or weights into this repository.

## Development

- [Architecture](docs/ARCHITECTURE.md)
- [Garlic 27B integration](docs/GARLIC_27B_INTEGRATION.md)
- [Universal file workflow](docs/FILE_WORKFLOW.md)
- [Input and UX](docs/INPUT_UX.md)
- [Safety model](docs/SAFETY.md)
- [Roadmap](docs/ROADMAP.md)
