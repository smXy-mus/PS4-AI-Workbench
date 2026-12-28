# PS4 AI Workbench

A Garlic-based local AI file and coding workbench for **PS4 / PS4 Slim / PS4 Pro**, designed for **DualShock 4** and **keyboard + mouse**.

The primary model target is **Ternary Bonsai 2.5 27B**, running through Garlic LLM's PS4-native inference engine. Workbench adds a safe workspace, file ingestion, AI tool calls, diff review, backups, and export.

## Product direction

This project will build on the open-source Garlic LLM application rather than attempt to reimplement its PS4 GPU inference engine. The preferred end state is one integrated PS4 application: Garlic keeps the 27B model loaded while Workbench screens and file tools operate in the same process.

A separate Workbench app that expects Garlic to remain running in the background is not the baseline design.

## Current status

**Stage: Garlic 1.23 source integration groundwork.** The pinned bootstrap and additive C99 workspace overlay are committed on `garlic-integration`. Upstream build, API, engine, UI, and main-loop integration points have been inspected. The upstream source has not yet been checked out in a build workspace, compiled, or run; there is no installable PKG.

Completed in this stage:
- Garlic 1.23 / 27B integration plan.
- Universal file workflow and format-support tiers.
- OpenAI-compatible tool catalog for workspace listing, bounded reads, search, and staged create/update/delete proposals.
- Pinned Garlic 1.23 source bootstrap scripts, additive C99 workspace overlay, and verified upstream integration notes.
- Portable C++17 workspace core for sandboxed listing, text reads, text search, and inert file-change proposals.
- Host test target and GitHub Actions workflow.

Not yet verified:
- Garlic launch on firmware 14.05.
- 27B full-memory mode on the target PS4 Slim.
- PS4 SDK/toolchain and integrated build.
- Actual UI, filesystem executor, diff engine, and PKG.

## Primary model and runtime

- Model: **Ternary Bonsai 2.5 27B**.
- Runtime: **Garlic LLM 1.23**.
- Model package: approximately 6.8 GB; model weights are in Garlic's own converted format and must not be treated as generic GGUF weights.
- API: OpenAI-compatible `/v1/chat/completions`, including tool/function calling.
- Context: up to 32K tokens with Garlic's second memory block; reduced mode may be limited to 16K.
- Firmware 14.05 is a test target, not a confirmed supported version. Garlic's published list includes 14.00 and 14.02, not 14.05.

See [Garlic 27B integration](docs/GARLIC_27B_INTEGRATION.md).

## Main capabilities

1. Workspace picker and file explorer.
2. File ingestion for source code, text, documents, archives, and image/media metadata through format-specific adapters.
3. AI task prompt with bounded file context.
4. Garlic 27B tool calling for listing, reading, and searching workspace files.
5. Staged multi-file create/update/delete proposals.
6. Diff review, explicit approval, backups, operation history, and rollback.
7. Export of finished files or ZIP bundles.
8. DualShock 4 and keyboard/mouse input.
9. Allowlisted validation tasks; no unrestricted shell access for the model.

## Repository layout

```
docs/                 Architecture, UX, safety, Garlic and file workflow
src/
  ai/                 Tool catalog and provider integration
  app/                Application lifecycle and routing
  ui/                 Explorer, editor, diff, history, AI panels
  input/              Controller and keyboard/mouse abstraction
  workspace/          Safe workspace and file operations
  editor/              Text buffer, tabs, search, diff
  history/             Backups and rollback
  tasks/               Allowlisted task runner
tests/                 Host-side tests for portable logic
```

## Safety principles

- All paths are relative to a user-selected workspace.
- The model can propose changes but cannot silently apply them.
- No arbitrary shell or process execution exposed to the model.
- No access to console system, title, or save-data areas.
- Binary formats require dedicated parsers; raw binary bytes are not sent as text.
- Original files remain untouched until the user approves the diff.

## Licensing

Garlic application code is GPL-3.0. Any distributed derivative must comply with that licence and preserve required notices/source availability. The 27B model has its own Apache-2.0 licence and attribution. Do not copy model packages or weights into this repository.

See [licensing and integration notes](docs/GARLIC_27B_INTEGRATION.md#licensing-and-attribution).

## Development

- [Architecture](docs/ARCHITECTURE.md)
- [Garlic 27B integration](docs/GARLIC_27B_INTEGRATION.md)
- [Universal file workflow](docs/FILE_WORKFLOW.md)
- [Input and UX](docs/INPUT_UX.md)
- [Safety model](docs/SAFETY.md)
- [Roadmap](docs/ROADMAP.md)
