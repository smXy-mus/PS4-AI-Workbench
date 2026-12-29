# Garlic 1.23 API tool-call protocol (development adapter)

This document describes the pinned HTTP protocol for host tests and optional diagnostics. **It is not the production Workbench runtime path.** The final app must use a transport-neutral, same-process adapter to Garlic's already-loaded model and must work with networking disconnected. See [Garlic 27B integration](GARLIC_27B_INTEGRATION.md) for the source inspection and refactor plan.

## Confirmed API behavior

- Base URL: `http://<ps4-address>:8080/v1`.
- API must be enabled in Garlic settings or with L3.
- Endpoints: `GET /v1/models`, `POST /v1/chat/completions`, `GET /health`, `GET /openapi.json`.
- The 27B context is 32768 tokens with the second memory block, 16384 without it. `/v1/models` reports `context_length`.
- One request runs at a time. Up to eight requests can wait; further requests return 503 `busy` with `Retry-After: 5`.
- Tool calls use OpenAI-compatible `tools` definitions and return `tool_calls` with `finish_reason: "tool_calls"`.
- Send tool results back as `role: "tool"` messages with the matching `tool_call_id`.
- `tool_choice` supports `auto`, `none`, `required`, or a named function.
- `parallel_tool_calls: false` requests one call per response.
- Streamed tool calls are emitted as complete calls at the end of the stream.
- Since 1.23 the server keeps state at the last tool-call turn, so sequential agents do not reread the entire prompt at every step.
- Requests are limited to 1 MiB and context includes messages, tool definitions, and completion.
- An optional Bearer key can be enabled in Garlic settings or stored at `/data/garlic_api_key.txt`.

## Development/diagnostic client loop

1. Query `/health`; if busy, wait according to `Retry-After` and retry with a bounded timeout.
2. Query `/v1/models`; require a loaded model entry identifying the 27B and read `context_length`.
3. Build a compact system instruction, user task, selected file excerpts, and the five allowlisted tool definitions from `src/ai/tool_catalog.json`.
4. Send `POST /v1/chat/completions` with `parallel_tool_calls: false`.
5. If the assistant returns `tool_calls`, validate each call against the local allowlist and JSON schema.
6. Pass each call to `wb_tools_dispatch()` with the active workspace and proposal store. The dispatcher validates the function name, argument object, field types, path policy, and per-operation limits.
7. Execute list/read/search against the selected workspace; create/update only stage proposals. The dispatcher has no delete, shell, process, or direct-apply tool.
8. Append each tool result with the matching `tool_call_id`, then send the updated conversation.
9. Stop on a final assistant answer, a cancellation, a context error, a bounded iteration limit, or an unrecoverable API error.
10. Show staged changes in the diff UI; only explicit user approval can apply them.

## Current code boundary

`src/ai/workbench_tools.c` implements the allowlisted JSON dispatcher and is included by the Garlic overlay script. Host tests exercise recursive listing, bounded reads, literal search, proposal staging, traversal rejection, and unknown-tool rejection. `src/ai/workbench_agent_protocol.c` now parses one non-streaming Garlic completion, extracts one bounded tool call, formats the assistant `tool_calls` plus matching `role: tool` messages, builds the initial system/user messages, appends follow-up messages, and builds bounded non-streaming request JSON with `parallel_tool_calls: false`. It extracts the `tools` array from the catalog packaged at `/app0/assets/workbench_tools.json`. `wb_agent_execute_reply()` connects a parsed call to `wb_tools_dispatch()` on the workspace-owning thread; the host test verifies that a create-file call stages a proposal without creating the destination file. The in-process Workbench adapter now calls the existing Garlic request runner directly through a bounded memory sink on that same model-owning thread. The UI task/result path is connected; actual model/tool behavior and PS4 runtime remain unverified.

## Bounded session core

`workbench_agent_session.c` now owns the bounded request/tool/follow-up state machine independently of Garlic's UI and socket layer. It allocates its large JSON buffers on the heap, makes at most eight model requests, checks cancellation between transport and dispatch stages, rejects malformed/oversized completions, and returns the final assistant text separately from staged proposals. Transport and dispatch are injected callbacks so host tests can exercise the orchestration without a PS4 socket or model.

This session is now wired to the in-process Garlic adapter. Its transport callback runs synchronously on the model-owning thread; its dispatch callback uses the same thread to access the workspace/proposal store. No worker or network request is involved. The session module is safe to use only when those callback ownership rules are honored.

## Failure handling

- `400 context_length_exceeded`: reduce selected file excerpts and retry once; never silently truncate code in the middle of a token or source file.
- `413`: request is over 1 MiB; split the task into smaller independent batches.
- `503 busy`: respect `Retry-After`; do not create concurrent generation loops.
- `model_loading`: wait for the model switch/restart to finish, then re-check `/v1/models`.
- Missing or invalid API key: show a clear connection/authentication error; never log the key.
- Unknown tool, malformed arguments, or path-policy violation: reject the call and return a bounded error to the model.

## Security boundary

The model is not a privileged process. Tool execution is an application feature with strict allowlisting. It must never expose shell execution, arbitrary process execution, absolute-path reads, symlink traversal, or system/title/save-data paths.

The API is network-accessible while enabled. For the final integrated application, prefer an in-process tool dispatcher over a network loopback client if the upstream app architecture permits it. If a network API client is used during development, require an API key and keep it on a trusted local network.

## Workbench UI integration constraints

The pinned Garlic main loop takes queued API jobs before it dispatches the current frame's controller input. The Workbench overlay is therefore able to keep the API queue serviced while its screen is open; it must not add an early return before the existing `api_take()` block.

The overlay patch now redirects `api_chat_begin()` and `api_chat_step()` rendering to the saved Workbench backdrop while the Workbench is active, so API inference does not replace the explorer with Garlic's chat screen. The main thread remains occupied by inference during that request; the live agent UI still needs a task/progress state and cancellation handoff.

The current Workbench integration deliberately does not use a worker. Its task runner calls the in-process adapter synchronously on Garlic's model-owning thread:

1. The Workbench prompt/editor owns the user task and selected workspace.
2. A worker thread sends a non-streaming `/v1/chat/completions` request with `parallel_tool_calls: false`. It must never block the main UI thread.
3. The existing Garlic main loop services the request through its normal API queue and keeps the already-loaded model as the sole inference owner.
4. The worker parses the response with `wb_agent_parse_completion()`. For a tool call, it posts the parsed bounded call to a main-thread command queue; the owner thread invokes `wb_agent_execute_reply()` and returns the assistant/tool messages to the worker. The worker must never mutate the proposal store directly while the UI can inspect or apply it.
5. It appends the assistant `tool_calls` message and matching `role: "tool"` result messages, then submits the next turn. Stop after a small fixed number of tool rounds (initially 8), on cancellation, or on an API error.
6. Once the model returns a final answer, the worker posts the result and pending proposal IDs back to the Workbench UI. Apply/Discard stays on the UI thread and is never an AI tool.

Security and rendering requirements:

- Prefer a loopback-only Garlic API listener for this internal client. If the listener remains LAN-accessible, require a configured Bearer key and do not silently enable an unauthenticated network API.
- Do not connect to `127.0.0.1:8080` synchronously from Garlic's model/main thread. The request must originate from a separate worker so the main loop remains free to consume the queued API job.
- `api_job()` currently uses Garlic's chat renderer while it generates. Before exposing it through Workbench, make its progress/end callbacks render the Workbench screen when that mode is active; do not let the chat renderer replace the explorer or diff review.
- Keep the API response non-streaming for the first implementation. Streaming and partial-call cancellation can follow after the request/response state machine is tested.
- Preserve the API's 1 MiB request limit, cap conversation history and tool rounds, and reserve completion tokens from the model's reported context length.
- The proposal store and workspace are main-thread-owned until a tested lock/ownership model exists. A worker cancellation must close its socket and leave already-staged proposals available for explicit review; it must never auto-apply or auto-discard them.


## In-process Workbench adapter (implemented; build/device validation pending)

The Workbench task path now invokes Garlic's existing `api_job()` directly on the model-owning main thread. It supplies the same bounded OpenAI-compatible request JSON built by `workbench_agent_session.c`, but assigns a reserved in-process sink descriptor (`API_LOCAL_FD`) rather than a socket. `api_send()` writes into a caller-owned memory buffer for that descriptor, and `api_client_gone()` treats it as an in-process request. The adapter strips the HTTP framing and returns only the completion JSON to the session state machine.

This deliberately reuses Garlic's native prompt builder, tokenizer, context/cache handling, reasoning, tool-call token handling, and generation loop. It does not call `api_enable()`, open a socket, start a worker, use loopback, require network access, or instantiate a second model. Cancellation through Circle is propagated from Garlic's prompt/generation step to the Workbench session. The Workbench stays visible during generation and displays the final answer in its result preview.

The session's transport callback calls `api_local_complete()`; its dispatch callback calls `wb_agent_execute_reply()` on the same main thread that owns the workspace and proposal store. The loop supports ordinary assistant turns with an empty tool catalog as well as tool-enabled turns. Tool writes remain staged proposals; the model cannot apply or discard them. The current UI exposes the staged changes through Ctrl+R review.

The integration patch is idempotent and runs against the pinned Garlic commit. Host CI verifies the overlay is applied twice and builds/tests the portable Workbench host targets; it does not compile the patched Garlic application. A successful host build is not a substitute for an OpenOrbis Garlic/PKG build, a real PS4 launch, model loading, or a device-side tool-call test. The 27B model weights remain external and runtime feasibility remains unverified on target hardware.
