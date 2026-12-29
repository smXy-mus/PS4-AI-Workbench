# Garlic LLM 27B integration

## Decision

The target inference backend is **Garlic LLM 1.23 with Ternary Bonsai 2.5 27B**. Do not implement a second inference engine and do not attempt to load the 27B weights with llama.cpp or another generic runtime.

The preferred product direction is a **Garlic-based integrated application**: keep Garlic's PS4 GPU inference path and add the Workbench workspace, editor, review UI, and file tools in the same application. A separate Workbench PKG that expects Garlic to remain running beside it is not the baseline design; PS4 foreground-app and memory constraints make that an unreliable assumption.

## Upstream facts to preserve

- Upstream project: https://github.com/leonardo-alegria/garlic-llm
- Initial integration baseline: [Garlic 1.23 commit `6b7dee70698a2dd21d0e9509316a23bff6e1557c`](https://github.com/leonardo-alegria/garlic-llm/commit/6b7dee70698a2dd21d0e9509316a23bff6e1557c). Re-check upstream before rebasing; do not silently track a moving branch.
- Upstream application code: GPL-3.0.
- Target model: Ternary Bonsai 2.5 27B, model weights retain their own Apache-2.0 licence.
- The 27B package is approximately 6.8 GB and contains the application plus the model in Garlic's own converted format.
- Garlic 1.23 exposes an OpenAI-compatible API at `http://<console-ip>:8080/v1`.
- `POST /v1/chat/completions` supports OpenAI-style function/tool calling. The model returns `tool_calls`; the client executes each approved tool and sends its result back as a `role: "tool"` message.
- `GET /v1/models` reports the loaded model and its context length. The 27B context is up to 32K tokens with the second memory block and 16K in reduced mode.
- Only one model request runs at a time. The API has a bounded queue; the client must handle busy responses and `Retry-After`.
- The API is disabled until enabled in Garlic's UI/settings. If an API key is configured, the client must send it as a Bearer token.
- Garlic 1.23 supports requests up to 1 MiB. Workbench must still keep requests smaller and budget context carefully.

These are upstream 1.23 facts, not proof that firmware 14.05 works. The upstream published firmware list includes 14.00 and 14.02 but does not list 14.05.

## Integration modes

### Required: same-process local integration

Fork or otherwise build on the Garlic application source under its GPL-3.0 terms. Add Workbench modules to the same application process so the loaded 27B model remains resident while the user chats, reasons, writes, codes, and optionally works with files. Ordinary assistant use must not require an HTTP request, internet connection, companion device, or remote service.

Required modules:
1. Workspace picker and safe filesystem service.
2. File-type registry and text extraction adapters.
3. Model tool catalog and tool-call loop.
4. Proposal store for generated edits.
5. Diff review, apply, backup, and rollback.
6. DualShock 4 and keyboard/mouse Workbench screens.

Do not modify the inference kernels or model weight format unless a demonstrated requirement makes it unavoidable.

### Development/diagnostic only: HTTP API

The OpenAI-compatible API is useful for host-side protocol tests and optional diagnostics. It is not the production Workbench inference transport. Do not build the final on-console assistant around `127.0.0.1:8080`, a LAN address, an API key, or a companion client. No network listener should be enabled merely to make the Workbench work.

## Model selection and context policy

- Pin the target model to the 27B entry reported by `GET /v1/models`; do not guess an undocumented model identifier.
- At startup, call `GET /health` and `GET /v1/models`.
- Read `context_length` from the model response and reserve space for system instructions, tool schemas, file excerpts, conversation, and output.
- Never send entire directory trees or large files by default. Use file listing, bounded reads, search, and chunked excerpts.
- Prefer a focused task bundle: user request + selected files + relevant search results.
- If the server reports busy, wait according to `Retry-After`; do not flood the console with concurrent generations.
- If the selected model is not the 27B, show that clearly and do not silently claim a 27B result.

## Tool-call contract

The model may request only the functions declared in `../src/ai/tool_catalog.json`. Tool calls are proposals for application-side operations, not direct filesystem authority.

The application must:
1. Parse and validate the complete tool-call JSON.
2. Reject unknown tool names and malformed arguments.
3. Resolve all paths against the active workspace.
4. Enforce per-call and per-task size limits.
5. Return only the requested bounded result.
6. Treat write/delete calls as proposed changes stored in a staging area.
7. Require explicit user approval in the diff UI before applying changes.
8. Record hashes and backups for every applied operation.

The model must never receive an unrestricted shell, arbitrary process execution, or direct access to system/title/save-data paths.

## API compatibility checklist

- [ ] Detect Garlic 1.23 or a later explicitly tested compatible API.
- [ ] Confirm `GET /health`, including busy/waiting fields.
- [ ] Confirm `GET /v1/models` identifies the loaded 27B model and context length.
- [ ] Confirm Bearer-key handling when configured.
- [ ] Send a small request with one tool definition.
- [ ] Handle a non-streamed tool call.
- [ ] Handle a streamed tool call (calls arrive as complete objects at the end of the stream).
- [ ] Return tool output as a `role: "tool"` message with the matching tool-call ID.
- [ ] Test multiple sequential tool calls and bounded queue behavior.
- [ ] Test context overflow and busy responses.
- [ ] Repeat all checks on the target PS4 Slim and firmware 14.05.

## Firmware and hardware gate

The target is PS4 Slim CUH-2208B on firmware 14.05 with GoldHEN. Upstream Garlic's published compatibility list does not currently include 14.05. Treat it as **unverified**, not compatible or incompatible, until an actual launch and model-load test is recorded.

The 27B is memory-sensitive. Test both the normal and reduced-memory paths if the upstream application exposes them. Do not promise full 32K context or full-model operation until verified on the target console.

## Licensing and attribution

Garlic's application code is GPL-3.0. A distributed derivative must comply with GPL-3.0, including preserving notices and providing the corresponding source under the licence's terms. The model weights have separate licensing; preserve their own notices and attribution. Do not copy the 6.8 GB model package or model weights into this repository.


## Pinned-source inference inspection (1.23)

The pinned source was inspected directly before choosing the local integration boundary:

- `chat/api.h` defines `ApiJob` as an HTTP socket descriptor plus a JSON request body. `api_take()` dequeues it, and `api_done()` closes the socket and frees the job.
- `chat/main.c` services `api_take()` in the main loop only when the app is not already generating or in voice mode. The same loop calls `generate_one()` for the interactive chat.
- `chat/api_run.inc` is included directly into `main.c`, so its static `api_job(ApiJob*)` can access the resident engine globals (`eng`, `next_token`, `pos`, `seed`) and calls `engine_run()` itself to read prompts and generate output.
- `api_job()` is not a reusable public inference function: it is coupled to an HTTP `fd`, API response serialization, API job callbacks, and chat-screen callbacks (`api_chat_begin/reply/step/end`). It is static and not declared in a public header.
- The API server in `chat/api.c` listens on the console's network interface when enabled; this is not a safe or acceptable hidden dependency for an offline product.

### Correct refactor direction

Do not call the static `api_job()` from Workbench and do not fake a local API request. Refactor the existing prompt/inference path into a transport-neutral internal request/result layer while keeping a single inference owner:

1. Extract a bounded request structure from the HTTP-specific `ApiJob` (messages, tool definitions, sampling/context settings, cancellation token).
2. Extract response events from HTTP serialization (assistant text, reasoning if supported, tool calls, usage, terminal error) into a bounded sink/callback interface.
3. Keep prompt templating, tokenizer use, context cache/park logic, `engine_run()`, sampling, and tool-token parsing on Garlic's existing model thread.
4. Implement two thin frontends: the current HTTP adapter (optional diagnostics) and the Workbench in-process task adapter (production).
5. Route progress and cancellation through the Workbench UI callbacks without making the render/input loop block on a socket or second thread.
6. Keep tool execution on the application-owned thread and pass only validated, bounded tool requests/results between model and UI.
7. Add model-only requests with an empty tool list; the user must be able to chat without selecting a workspace.
8. Verify no external network traffic occurs during normal offline tasks.

The main-loop generation path and API job are intertwined with substantial engine/cache state. This is a deliberate refactor task, not a trivial wrapper around `engine_run()`. Reuse Garlic's existing prompt and engine machinery; do not create a second tokenizer, engine, or copy of model weights.


## First in-process task path

The Workbench now has a first user-facing bridge into Garlic's resident model loop:

- In the Workbench explorer, press **Ctrl+Enter** and enter a natural-language task.
- The UI queues the text in a bounded 2 KiB buffer and closes the explorer screen.
- The patched Garlic main loop consumes that task and calls Garlic's existing `start_turn()`; generation therefore uses the already-loaded model, tokenizer, GPU engine, and normal cancellation path.
- No HTTP request, loopback socket, LAN listener, companion process, or second model copy is involved.

This is the first inference connection, not yet the complete agent integration. The submitted task currently runs as an ordinary Garlic chat turn. Workspace context injection, model tool-call parsing/dispatch into the Workbench proposal store, task progress UI, and safe return to the workspace remain separate follow-up work. The queue is single-slot; a second task cannot overwrite a pending task. The model runtime and PS4 build still require verification against the pinned upstream checkout and target firmware.

## Local tool-loop integration boundary (pinned Garlic 1.23)

A second inspection of the pinned source establishes that Garlic already has native Qwen tool-call support inside its inference path:

- api_run.inc recognizes the model's <tool_call> / </tool_call> token IDs while generating, withholds call text from ordinary streamed output, and parses completed calls through api_parse_tool_calls().
- api_proto.h defines ChatRequest, ApiToolCall, api_chat_parse_pool(), api_parse_tool_calls(), and the completion JSON writer. The parser uses tool schemas to preserve string, number, boolean, and object argument types.
- api_job(ApiJob*) owns prompt construction, context/cache handling, the call to api_turn(), token generation, and final completion serialization. It currently assumes an HTTP file descriptor for cancellation checks and output.
- main.c's ordinary start_turn() / generate_one() path does not currently install tool schemas or dispatch <tool_call> blocks. A normal chat turn from Workbench therefore does not activate tools.

### Required production change

Refactor the Garlic request runner into a transport-neutral main-thread function, rather than making Workbench call the HTTP server or creating a fake loopback client:

1. Split api_job() into request execution and output delivery. The execution core accepts a validated request body / parsed request and returns a bounded completion result through a callback or result structure.
2. Keep api_turn(), api_read_prompt(), engine_run(), token/cache management, api_parse_tool_calls(), and single-thread model ownership inside Garlic's existing main thread.
3. Make the HTTP adapter a thin wrapper around the execution core. It retains current socket cancellation and HTTP response behavior.
4. Add a Workbench adapter that invokes the same execution core directly with no socket, listener, HTTP request, or network library. It receives the completion structure directly.
5. For a tool call, use the existing Workbench protocol parser and wb_agent_execute_reply() to validate and dispatch exactly one allowlisted call. Append the assistant tool-call message and matching tool result to the bounded conversation, then invoke the core again. Stop after WB_AGENT_MAX_ROUNDS, cancellation, invalid response, or a hard buffer/context limit.
6. Use the active workspace only when it is open. Model-only chat must run with an empty tool list and no workspace dependency.
7. Keep write operations as staged proposals. The model must never apply a proposal directly; the user approves it in the existing diff review screen.
8. Add host tests for the transport-neutral result adapter and PS4 build tests for the patched Garlic source. Do not claim local tool calling works until a real Garlic build exercises a read call, a staged write proposal, a returned tool result, and a final assistant answer.

This refactor reuses Garlic's actual model/tool token handling and avoids a second inference engine. The existing WbAgentSession remains a host-testable protocol/session abstraction; its HTTP-style transport callback is not itself the production PS4 transport.
