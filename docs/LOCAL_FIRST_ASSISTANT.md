# Local-first universal assistant contract

## Product requirement

PS4 AI Workbench is a **general-purpose assistant that runs locally on the PS4**. It is not a cloud client and it is not merely a file editor with a chat panel.

After the application, model, and optional local resources are installed, ordinary assistant use must not require an internet connection, a remote API key, a PC, a phone, or a companion server. No prompt, file content, conversation, or model output may be sent off-console by default.

The target inference engine remains Garlic LLM 1.23 with Ternary Bonsai 2.5 27B. Workbench must call the already-loaded model through an in-process integration seam wherever possible. Garlic's HTTP API is a development/diagnostic compatibility surface, not a runtime dependency for the final integrated app. If an internal loopback bridge is temporarily required, it must remain on 127.0.0.1, never bind to LAN, and must not be required for offline operation.

## What "universal assistant" means

The model must be useful even when no file or workspace is selected. The initial product scope includes:

- General conversation, explanations, brainstorming, planning, and question answering from the model's learned knowledge.
- Reasoning, summarization, translation, rewriting, and structured text generation.
- Programming help: explain code, draft snippets, review pasted code, reason about errors, and propose source changes.
- Work with user-provided text and structured data, including tables, lists, JSON, and CSV-like content.
- Optional local tools: calculator, date/time formatting, text transforms, local workspace search/read/proposals, and safe application settings.
- Context-aware tasks using explicitly selected files or text, without requiring the workspace to be open for ordinary chat.

These capabilities must be exposed as coherent task modes or tools, not hard-coded prompt examples. Model-only answers must remain available when all tools are disabled.

## Local capability boundary

### Available offline
- The loaded local model and its tokenizer.
- Conversation history and settings stored on the console.
- User-entered prompts, pasted text, and locally selected files.
- Deterministic built-in utilities and allowlisted filesystem operations.
- Local document extraction adapters that are bundled with the application.

### Not assumed to be available
- Web search, cloud inference, remote embeddings, hosted OCR/transcription, external package registries, or remote storage.
- A second device or another PS4 application running in the background.
- Any network service, even on the local network, as a prerequisite for chat.

If an optional online capability is added later, it must be visibly optional, disabled by default, separately permissioned, and must fail closed to a useful offline experience.

## Runtime architecture

1. Garlic owns model loading, tokenization, inference scheduling, and GPU resources.
2. Workbench submits prompts through a narrow same-process model adapter. It must not load a second copy of the model.
3. The adapter returns bounded completion events and cancellation/progress state to the UI without blocking the render/input loop.
4. The agent orchestrator may request allowlisted local tools. Tool execution is application-side and validates every name, argument, path, and size.
5. Tool results are fed back to the same resident model for further reasoning.
6. Final answers, task history, and staged file proposals are displayed and persisted locally.
7. A missing tool, unsupported file type, or unavailable optional service must not prevent ordinary chat.

The exact Garlic inference entry points and thread ownership must be verified against the pinned source before implementing the adapter. Do not invent an API or call model internals from an unsafe thread. Preserve Garlic's single inference owner and GPU lifecycle.

## Tool families and safety

| Family | Initial offline behavior | Approval |
|---|---|---|
| General assistant | Model-only response | None |
| Text and code | Analyze pasted/selected text; generate suggestions | User controls use |
| Calculator and transforms | Deterministic bounded local functions | None |
| Workspace read/search | Read-only, bounded, sandboxed | None |
| Workspace create/update | Stage a proposal and show a diff | Explicit Apply |
| App preferences | Change a narrow allowlist of Workbench settings | Explicit confirmation |
| System operations | No shell or arbitrary process execution | Not exposed |

Never give the model unrestricted shell access, arbitrary process execution, raw device access, or direct write access to protected PS4 paths. File operations remain confined to a user-selected Workbench workspace.

## Resource and reliability policy

- Never silently fall back to cloud inference.
- Never silently switch to a different model or claim 27B when another model is loaded.
- Report model unavailable, insufficient memory, context overflow, and unsupported capability distinctly.
- Keep UI input/rendering responsive during inference; cancellation must be cooperative.
- Bound prompt size, history, tool rounds, tool output, and all allocations.
- Avoid duplicating model weights or large context buffers.
- Persist conversations and preferences locally with bounded storage and a clear reset/export path.
- If the 27B model cannot fit or run reliably on target hardware, report measured constraints. Do not disguise a smaller model or remote service as local 27B.

## Acceptance tests

- [ ] Disconnect the console from the internet and launch the app.
- [ ] Complete a general conversation with no workspace selected.
- [ ] Complete a reasoning/summarization task using only pasted text.
- [ ] Complete a code explanation task without opening a file.
- [ ] Use a deterministic local utility while offline.
- [ ] Select a local file, ask a question about it, and receive a response.
- [ ] Stage a file edit, inspect the diff, and explicitly apply or discard it.
- [ ] Confirm no external network request is made during all offline tests.
- [ ] Confirm conversation history survives an app restart.
- [ ] Confirm inference does not freeze input/rendering and cancellation works.
- [ ] Confirm behavior and memory use with the target 27B model on the actual console.

A beta cannot be called local-first until the offline general-chat test passes. Passing file-edit tests alone is insufficient.
