# PS4 AI Workbench

A native PS4 homebrew coding workspace designed for **DualShock 4** and **keyboard + mouse**.

The goal is to make the console itself a useful local development station: browse project files, edit source code, review AI-proposed changes, apply or revert patches, and run only explicitly allowed local tasks.

## Project status

**Stage: architecture and repository scaffold.** No installable PKG is claimed yet.

Target hardware: PS4 / PS4 Slim / PS4 Pro  
Initial target environment: GoldHEN-enabled console  
Primary target: PS4 Slim (CUH-2208B, firmware compatibility to be verified)

## Product principles

- Controller-first UI, with full keyboard and mouse support.
- Offline-first operation; no cloud account required for core file editing.
- AI inference is a separate backend and must be optional.
- Never silently overwrite project files: show diffs and keep reversible backups.
- Restrict file operations to a user-selected workspace.
- Explicitly allowlist executable tasks; no arbitrary shell execution by default.
- Keep the UI responsive on PS4-class hardware.

## Planned features

1. File explorer with project/workspace selection.
2. Source editor with syntax highlighting, search, and tabs.
3. Diff viewer with accept/reject controls.
4. Operation history and rollback.
5. Task runner for allowlisted commands and project scripts.
6. Optional local LLM adapter (including a future Garlic LLM API integration, subject to compatibility testing).
7. DualShock 4 navigation, touchpad support where available, and keyboard/mouse input.

## Repository layout

```
docs/                 Architecture, UX, security, build notes
src/
  app/                Application lifecycle and routing
  ui/                 Screens and shared UI components
  input/              Controller and keyboard/mouse abstraction
  workspace/          Safe workspace and file operations
  editor/             Text buffer, tabs, search, diff
  history/            Backups and rollback
  ai/                 Provider-neutral AI interfaces
  tasks/              Allowlisted task runner
tests/                Host-side tests for portable logic
```

## Important compatibility note

PS4 homebrew SDK and firmware support must be verified before selecting final build flags or claiming a working PKG. Firmware 14.05 is a target for testing, not a confirmed compatibility claim. Keep platform-specific code isolated so portable components can be tested independently.

## Development

See:
- [Architecture](docs/ARCHITECTURE.md)
- [Input and UX](docs/INPUT_UX.md)
- [Safety model](docs/SAFETY.md)
- [Roadmap](docs/ROADMAP.md)

