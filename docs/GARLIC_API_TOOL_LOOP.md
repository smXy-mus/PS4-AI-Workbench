# Garlic 1.23 API tool-call protocol

This document follows the API section of the pinned upstream README at commit `6b7dee70698a2dd21d0e9509316a23bff6e1557c`.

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

## Workbench client loop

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

`src/ai/workbench_tools.c` implements the allowlisted JSON dispatcher and is included by the Garlic overlay script. Host tests exercise recursive listing, bounded reads, literal search, proposal staging, traversal rejection, and unknown-tool rejection. The remaining integration task is to connect Garlic's generated `ApiToolCall` objects and `role: tool` response messages to this dispatcher in the main model-turn coordinator. Do not implement this by making a blocking loopback HTTP request from Garlic's own model thread: the API server schedules inference on that same main thread.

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
