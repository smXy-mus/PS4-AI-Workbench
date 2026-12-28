# Architecture

## High-level design

PS4 AI Workbench is split into portable core logic and a thin PS4 platform layer. This avoids tying file operations, patch validation, and input mapping to a specific homebrew SDK.

```
┌────────────────────────────────────────────────────────┐
│                         UI                              │
│ Explorer │ Editor │ Diff │ History │ Tasks │ AI Console │
├────────────────────────────────────────────────────────┤
│ Input abstraction: DualShock 4 / Keyboard / Mouse       │
├────────────────────────────────────────────────────────┤
│ Application services                                    │
│ Workspace │ Patch review │ Backup/history │ Task runner │
├────────────────────────────────────────────────────────┤
│ AI adapter (optional)                                   │
│ Provider-neutral request/response + streaming           │
├────────────────────────────────────────────────────────┤
│ Platform layer                                          │
│ PS4 filesystem │ controller │ display │ networking      │
└────────────────────────────────────────────────────────┘
```

## Proposed modules

- **app** — startup, shutdown, screen routing, settings.
- **ui** — layout, widgets, explorer, editor, diff, task and AI panels.
- **input** — normalized actions independent of physical device.
- **workspace** — path validation, file reads/writes, directory listing.
- **editor** — text buffer, undo/redo, tabs, search, encoding/newline handling.
- **history** — snapshots and reversible operations.
- **ai** — provider-neutral interface; no dependency on a specific model.
- **tasks** — allowlisted task definitions and output capture.
- **platform/ps4** — SDK-specific filesystem, input, graphics, and network integration.

## File change transaction

1. Read the target file from the selected workspace.
2. Produce a proposed patch in memory.
3. Validate that the target remains inside the workspace.
4. Show a unified diff to the user.
5. On approval, write a backup and apply the patch atomically where supported.
6. Verify the resulting file and append an operation record.
7. Offer rollback from the history screen.

## AI integration

The AI subsystem must not own filesystem access. It may propose structured edits (path + patch/content), while the workspace service validates and applies them only after review. The first implementation should use a mock provider so UI and patch workflows can be tested without a model.

A future Garlic LLM adapter may use its local API if the API contract, authentication behavior, request limits, and firmware operation are verified on-device. Do not hard-code assumptions from older Garlic versions.

## Build strategy

The exact PS4 SDK/toolchain is not yet locked. First establish the portable core and host-side tests; then add the PS4 application entry point and rendering/input backends once the installed homebrew SDK is confirmed. Do not check in placeholder binaries or claim an installable PKG until a reproducible build succeeds.
