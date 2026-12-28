# PS4 AI Workbench

A Garlic-based local AI file and coding workbench for **PS4 / PS4 Slim / PS4 Pro**, designed for **DualShock 4** and **keyboard + mouse**.

The primary model target is **Ternary Bonsai 2.5 27B**, running through Garlic LLM's PS4-native inference engine. Workbench adds a safe workspace, file ingestion, AI tool calls, diff review, backups, and export.

## Product direction

This project builds on the open-source Garlic LLM application rather than reimplementing its PS4 GPU inference engine. The target is one integrated application: Garlic keeps the model loaded while Workbench screens and file tools operate in the same process.

## Current status

**Stage: first native explorer screen implemented in the overlay; integrated PS4 build not yet verified.**

Implemented on branch `workbench-gui`:
- Garlic 1.23 pinned source bootstrap and additive workspace overlay.
- C99 workspace path validation, directory listing, and bounded text reads.
- Native Workbench explorer screen rendered through Garlic's existing UI.
- OPTIONS + TRIANGLE opens/closes the explorer without replacing the normal chat controls.
- DualShock 4 navigation: Up/Down select, Cross opens, Circle goes back, Triangle closes, Square creates an empty file.
- Workspace root: `/data/workbench`.
- Text-file preview with a bounded preview; binary/oversized files are reported as unsupported by the text viewer.
- Host CI remains separate from the upstream PS4 SDK build.

Not yet implemented or verified:
- The overlay has not yet been run against a full Garlic checkout and compiled with OpenOrbis.
- File editing/saving, tabs, search, diff approval, backups, rollback, and export.
- Garlic tool-call dispatcher and AI task composer.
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
- The current explorer only reads files and creates new empty files.
- Existing file contents are not overwritten.
- The model must only propose changes; future write/apply support will require explicit review.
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
