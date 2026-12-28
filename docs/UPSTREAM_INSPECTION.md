# Garlic 1.23 source inspection

Inspection baseline: `leonardo-alegria/garlic-llm` commit `6b7dee70698a2dd21d0e9509316a23bff6e1557c`.

This document records facts verified from the pinned upstream source files. It is not a claim that the source has already been built or launched.

## Build inclusion

In `build_chat.py`, the application source list is:

```python
SOURCES = sorted((ROOT / "chat").glob("*.c"))
```

The 27B build is selected with `python build_chat.py --27b`. It sets the 27B compile define and builds the 27B title/package. This means a new `chat/*.c` source file is picked up automatically; no separate project-file edit is needed for a C module.

The 27B app's build uses the 27B assets and its own memory configuration. The upstream script describes the 27B model data file as `bonsai-2.5-27b-t1.bin` (5.64 GiB), looked up in the package or under `/data` for a plain build. Do not commit this file.

## Model and API ownership

- `chat/engine.c`: inference engine, GPU memory allocation, model loading, and GCN dispatch. Keep it unchanged unless a narrowly demonstrated requirement exists.
- `chat/api.c` / `chat/api.h`: HTTP server, request queue, API state, and socket lifecycle.
- `chat/api_proto.c` / `chat/api_proto.h`: HTTP/JSON parsing, OpenAI request structures, tool-call parsing, and response serialization.
- `chat/api_run.inc`: runs API requests against the model on the main thread, builds prompts, reads model output, and serializes returned tool calls.
- `chat/main.c`: PS4 lifecycle, controller, screen presentation, model ownership, and main event loop.

The upstream main loop takes an API job only while it is not generating and not in voice mode, calls `api_job(job)`, and then `api_done(job)`. The API's model work therefore stays in the existing main process and reuses the already-loaded model.

The API is an OpenAI-compatible server. Garlic returns `tool_calls`; a client normally executes them and sends matching `role: "tool"` results in the next request. Garlic does not automatically execute arbitrary client-defined filesystem functions. Workbench must implement and authorize those functions itself.

## UI and input

- `chat/ui.c` and `chat/ui.h`: software-rendered UI, text layout, chat, keyboard, settings, and screen buffers.
- `chat/main.c`: DualShock 4 polling through the Orbis pad API.
- The existing app has a console keyboard flow; OPTIONS can open the system keyboard for USB keyboard input.

The current UI is tightly organized around chat, keyboard, voice, and settings screens. A Workbench explorer/editor should be added as a distinct screen/mode, not forced into the chat renderer. Reuse the existing screen buffer, drawing helpers, font system, controller polling, and console keyboard behavior.

## Workbench integration plan derived from inspection

1. Keep `engine.c`, shaders, model loader, tokenizer, and extended-memory code untouched.
2. Add the C99 workspace filesystem module as a new `chat/*.c` source. The current overlay does this without modifying upstream files.
3. Add a distinct Workbench mode and screen entry point in `main.c`, with an explicit route back to chat.
4. Add drawing primitives/screen functions in `ui.c` and declarations in `ui.h`; preserve the existing 1920×1080 logical buffer.
5. Implement an internal agent coordinator around the existing API/tool-call protocol. It must not call the model recursively from a UI callback or while the main loop is already generating. Tool execution should be bounded and scheduled between model turns.
6. Add workspace tools to the model's tool definitions, validate tool arguments, execute read-only operations, and stage all writes/deletes for user review.
7. Keep the 27B model resident; do not start a second model process or duplicate its weights.

## Current integration boundary

The C99 workspace module in `src/workspace/workspace_c.c` provides:
- workspace root canonicalization;
- workspace-relative path validation;
- existing-path containment checks (including resolved symlink containment);
- non-recursive directory listing with symlink entries skipped;
- bounded regular-text-file reads;
- safe resolution of a not-yet-existing destination.

The bootstrap overlay copies the module to `vendor/garlic-llm/chat/workspace_c.c` and `.h`. The upstream build glob includes it automatically.

Still missing:
- actual checkout and application of the overlay in a build workspace;
- a PS4 toolchain compile;
- wiring the module to the UI and Garlic's tool-call loop;
- proposal staging, diff, backups, apply, and rollback;
- a build and launch test on firmware 14.05.

## Test status

The portable C and C++ workspace tests are included in CMake and GitHub Actions. No successful CI run or PS4 build is recorded yet. Do not mark the integration as built until a workflow run or local build provides an actual result.
