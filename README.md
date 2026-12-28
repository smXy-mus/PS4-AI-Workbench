# PS4 AI Workbench

A Garlic-based **offline, general-purpose local AI assistant and workbench** for **PS4 / PS4 Slim / PS4 Pro**, designed for DualShock 4 and full keyboard/mouse navigation. File editing is one capability, not the product's entire purpose.

The target model is **Ternary Bonsai 2.5 27B** in Garlic LLM's native PS4 inference runtime. Model weights are external and must never be committed to this repository.

## Local-first product requirement\n\nAfter installation of the application, model, and optional local resources, ordinary assistant use must work without internet, cloud APIs, a remote key, a PC, a phone, or a companion server. The app must answer general questions and help with reasoning, writing, translation, summarization, structured text, and programming even when no workspace is selected. Optional local tools extend the assistant; they do not gate basic chat. No silent cloud fallback is allowed. See [Local-first universal assistant contract](docs/LOCAL_FIRST_ASSISTANT.md).\n\n## Current status

**Stage: host-tested workspace, proposal/review, protocol, and bounded agent-session core. Not yet a beta package.**

Implemented on `workbench-gui`:
- Pinned Garlic LLM 1.23 source overlay and repeatable overlay staging.
- Sandboxed workspace paths, bounded directory listing and text reads.
- Conflict-checked atomic text replacement with private backups.
- Allowlisted file tools for listing, reading, searching, and staging create/update proposals.
- Bounded proposal queue; model tool calls never write directly to workspace files.
- Unified-style diff review with explicit Apply/Discard confirmation.
- OpenAI-compatible completion parser, one-call-per-response enforcement, bounded request builder, and tool-result formatting.
- Callback-driven agent session state machine with an eight-request limit, cancellation checks, and bounded heap buffers.
- Native explorer, bounded text preview, manual text editing, backup-protected save, and one-step undo/redo.
- DualShock 4 controls, USB keyboard shortcuts, and native USB mouse pointer/click/wheel support.
- Workspace root: `/data/workbench`.

Host CI currently stages the overlay twice to check idempotence, verifies that Garlic's `main.c` includes only the Workbench header (Garlic compiles each `chat/*.c` separately), compiles the portable modules against host stubs/headers, and runs nine host tests.

## Not yet beta-ready

- The agent session has no PS4 HTTP transport or worker-thread/main-thread dispatch bridge yet.
- No task composer or final-answer panel is connected to the live model loop.
- The full Garlic application has not yet been compiled with OpenOrbis in this workflow.
- No installable PKG has been built and no console launch/input test has been completed.
- Firmware 14.05 compatibility and 27B memory/stability remain unverified.
- Persistent proposal journal, rollback, export, tabs, large-file editing, and binary/document adapters remain future work.

## Model and runtime

- Model: **Ternary Bonsai 2.5 27B**.
- Runtime baseline: **Garlic LLM 1.23**, pinned at `6b7dee70698a2dd21d0e9509316a23bff6e1557c`.
- Garlic's OpenAI-compatible API is for development/diagnostics only; it must not be required for ordinary on-console use. The final app must use a verified same-process adapter to Garlic's resident inference runtime.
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

- [Local-first universal assistant contract](docs/LOCAL_FIRST_ASSISTANT.md)\n- [Architecture](docs/ARCHITECTURE.md)
- [Garlic 27B integration](docs/GARLIC_27B_INTEGRATION.md)
- [Agent protocol and tool loop](docs/GARLIC_API_TOOL_LOOP.md)
- [Universal file workflow](docs/FILE_WORKFLOW.md)
- [Input and UX](docs/INPUT_UX.md)
- [Safety model](docs/SAFETY.md)
- [Roadmap](docs/ROADMAP.md)
- [Beta package build](docs/BUILD_BETA.md)
