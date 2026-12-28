# Architecture

## Product decision

PS4 AI Workbench is being developed as a **Garlic-based integrated application**. Garlic LLM supplies the PS4-native GPU inference engine and the Ternary Bonsai 2.5 27B model. Workbench supplies file management, file-format adapters, AI tool execution, review, history, and export.

Do not create a second independent inference engine. Do not assume a separate PS4 application can keep Garlic running in the background while the Workbench app is foregrounded.

The standalone API adapter remains useful for host-side development and protocol tests, but it is not the final on-console architecture by itself.

## High-level design

```
┌────────────────────────────────────────────────────────────┐
│                    Integrated PS4 application              │
├────────────────────────────────────────────────────────────┤
│ Workbench UI                                                │
│ Explorer │ File preview │ Editor │ AI task │ Diff │ History│
├────────────────────────────────────────────────────────────┤
│ Input abstraction: DualShock 4 / Keyboard / Mouse           │
├────────────────────────────────────────────────────────────┤
│ Workbench services                                          │
│ Workspace │ Format adapters │ Proposal store │ Export       │
│ Patch review │ Backup journal │ Allowlisted validation      │
├────────────────────────────────────────────────────────────┤
│ Garlic AI runtime                                           │
│ Ternary Bonsai 2.5 27B │ Tokenizer │ PS4 GCN kernels         │
│ Garlic API/tool-call protocol                               │
├────────────────────────────────────────────────────────────┤
│ PS4 platform layer                                          │
│ Filesystem │ display │ controller │ keyboard/mouse │ network│
└────────────────────────────────────────────────────────────┘
```

## Module boundaries

- **app** — startup, shutdown, screen routing, settings.
- **ui** — explorer, preview, editor, diff, history, task and AI panels.
- **input** — normalized actions independent of physical device.
- **workspace** — path validation, bounded reads, directory listing, conflict-checked writes.
- **proposal store** — bounded, non-destructive staging of create/update text proposals with captured originals and content fingerprints.
- **formats** — text detection, document extraction, archive inspection, media metadata.
- **editor** — text buffer, undo/redo, tabs, search, encoding/newline handling.
- **history** — snapshots, hashes, reversible operations.
- **ai/tools** — tool catalog and application-side tool dispatcher.
- **ai/garlic** — adapter to Garlic's 27B runtime/API contract.
- **tasks** — allowlisted validators and output capture.
- **platform/ps4** — SDK-specific filesystem, input, graphics, and network integration.

## Local-first universal assistant

The product must work offline after installation and must remain useful with no workspace selected. General conversation, reasoning, explanations, summarization, translation, code help, and structured text generation are core features; file operations are only one optional tool family.

The final runtime must use the already-loaded Garlic model through a same-process adapter. The OpenAI-compatible HTTP API is a development/diagnostic surface, not a required runtime dependency. Do not require a remote API, companion device, or internet connection. Never silently fall back to cloud inference.

The adapter must preserve Garlic's inference-thread and GPU ownership rules, deliver progress/cancellation without blocking the UI, and pass bounded completion events to the agent orchestrator. Verify the actual pinned Garlic inference entry points before implementation; do not invent or call internal functions from an unsafe thread.

The agent must support model-only turns with all tools disabled. Optional local tool families include deterministic utilities, text transforms, selected-text analysis, workspace read/search, staged file proposals, and a narrow settings allowlist. Unsupported online capabilities must be clearly marked unavailable offline.

See [Local-first universal assistant contract](LOCAL_FIRST_ASSISTANT.md) for product scope, privacy boundary, resource policy, and offline acceptance tests.

## AI tool loop

1. Build a task bundle from the user's prompt and selected workspace context.
2. Send the prompt and declared tools to the Garlic 27B chat completion interface.
3. Parse returned tool calls and validate each name and argument.
4. Execute only read-only workspace tools automatically (bounded listing, reads, search).
5. Store create/update requests in the bounded proposal queue; keep delete disabled until its confirmation flow exists.
6. Return tool results to the model using the matching tool-call IDs.
7. Continue until the model returns a final answer or a bounded iteration limit is reached.
8. Show proposed changes and diffs to the user.
9. Apply only after explicit approval; create backups and journal records first.

The model never receives direct filesystem handles or unrestricted command execution.

## File change transaction

1. Resolve the target path against the selected workspace root.
2. Reject absolute paths, traversal, symlink escapes, and unsupported file types.
3. Read and hash the original file.
4. Store the model's proposed content in a staging area.
5. Show a diff and impact summary.
6. On approval, create a recoverable backup.
7. Apply using a temporary file and atomic rename where supported.
8. Verify the resulting hash and format.
9. Append an operation record and expose rollback.

## File formats

Use a registry of format adapters. Text formats are the first implementation target. PDF, Office documents, archives, images, audio, and video require dedicated parsers or extraction paths; do not pass raw binary data to the text model.

See [Universal file workflow](FILE_WORKFLOW.md).

## Garlic 27B runtime contract

Garlic 1.23 exposes an OpenAI-compatible API and supports tool calls. At startup, inspect `/health` and `/v1/models`; use the actual loaded model identifier and reported context length. Handle its one-request-at-a-time queue, busy responses, optional Bearer API key, and context overflow.

The 27B model is Ternary Bonsai 2.5. Its weights are stored in Garlic's own converted format. Keep the upstream inference engine and kernels intact unless a concrete integration requirement demands a change.

See [Garlic 27B integration](GARLIC_27B_INTEGRATION.md).

## Build strategy

The upstream Garlic source and build process are the baseline for the integrated app. Preserve upstream GPL-3.0 notices and document local modifications. First add portable Workbench modules and host-side tests; then integrate the PS4 UI and platform code using the upstream OpenOrbis toolchain.

Do not claim a working PKG until a reproducible build succeeds and the result launches on the target hardware. Firmware 14.05 remains unverified until tested.


## Garlic translation units

Garlic's `build_chat.py` compiles every `chat/*.c` file separately. Workbench C sources are copied into that directory and must remain separate translation units; `patch_garlic_main.py` includes only `workbench_app.h` from `main.c`. It deliberately strips any legacy `.c` include lines to prevent duplicate symbol definitions at link time. The keyboard, mouse, workspace, protocol, session, and UI implementations are compiled by the normal source glob.
