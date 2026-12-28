# Universal file workflow

## User experience

1. The user selects a workspace folder.
2. The user adds files or folders to the current task, or chooses files from the workspace explorer.
3. The application identifies each format and reports what can be extracted.
4. The user describes the desired result in natural language.
5. The Workbench sends a bounded task bundle to Garlic 27B.
6. Garlic requests additional file context through declared tools when needed.
7. The model proposes file creation, updates, or deletion; it does not apply them.
8. The user reviews a multi-file diff and approves or rejects each change.
9. Approved changes are applied with backups and an operation journal.
10. The user exports the finished files or a ZIP archive to a chosen output folder.

## File format support tiers

### Tier 1 — native text

TXT, Markdown, JSON, XML, YAML, CSV, INI, C, C++, headers, Java, JavaScript, TypeScript, Python, HTML, CSS, GLSL, and shell-script text.

These formats can be read as text with encoding detection and bounded chunk reads. Preserve line endings and encoding when possible. Binary data disguised as text must be rejected safely.

### Tier 2 — document extraction

PDF, DOCX, XLSX, PPTX, and ODT require dedicated parsers or extraction libraries. The first implementation should extract text and basic structure only. It must not claim full-fidelity editing of these formats until round-trip tests exist.

For document editing, create a new output document from extracted content or use a format-specific writer. Keep the original unchanged until the user approves the output.

### Tier 3 — image and media

PNG, JPEG, and other image formats require a vision-capable model endpoint or a separate image-analysis path. The 27B text model must not be assumed to understand raw image bytes.

Audio and video require metadata inspection and optional transcription/decoding components. Do not pass raw media blobs into a text prompt.

### Tier 4 — archives and unknown binaries

ZIP and supported archive formats may be listed and selectively extracted into a temporary workspace after path traversal checks. Do not execute archive contents.

Unknown binary formats are classified and copied unchanged unless a safe, format-specific adapter exists.

## Current implementation boundary

The current Workbench overlay has a deliberately smaller manual-edit path than the complete AI workflow above:

- The explorer can preview eligible text files up to the current 4095-byte editor limit.
- Square opens Garlic's keyboard with the file contents prefilled; confirming the keyboard result requests a save.
- Before replacing a file, the workspace layer verifies that the on-disk bytes still match the version originally opened. A mismatch blocks the save rather than silently overwriting newer content.
- A backup is written under the workspace's hidden `.wb-backups/` directory, then the replacement is written to a temporary file and atomically renamed into place.
- Binary files and files outside the bounded text reader are not editable through this screen.
- This is source- and host-CI-validated behavior, not yet a verified PS4 runtime result.

A bounded AI tool dispatcher and a host-tested Garlic response bridge now exist as separate C modules. The response bridge parses one completion/tool call, formats the matching assistant/tool messages, and invokes the dispatcher on the workspace-owning thread. It accepts only the declared list/read/search/create-proposal/update-proposal tools, validates JSON argument types and unknown fields, keeps traversal inside the selected workspace, skips the internal `.wb-backups` tree, and caps reads/search results. Create/update calls stage into the in-memory proposal queue; they do not write destination files. The dispatcher is covered by host tests, but it is not yet called by Garlic's model-turn loop. For updates it captures the original text and its fingerprint; for creates it validates that the destination is new. Both retain proposed text, reason, and a proposed-content fingerprint. Staging never writes the destination. Proposals can be inspected or discarded. The queue is intentionally volatile. A bounded diff renderer and explicit host-side apply APIs now exist for updates and creates; the PS4 Apply/Reject UI and persistent operation journal remain unimplemented.


### Proposal diff renderer

The proposal review foundation now includes a display-only unified-style line diff:
- It compares original and proposed text without changing either buffer.
- It preserves line-ending presence when comparing lines and marks final lines without a newline.
- It uses a bounded LCS table with a maximum of 256 lines per side and a caller-provided output buffer.
- It rejects embedded NUL bytes, excessive line counts, and insufficient output capacity.
- The output is for review only; it is not parsed or applied as a patch.

The proposal store exposes `wb_proposals_render_diff()` and host-side `wb_proposals_apply_update()` / `wb_proposals_apply_create()` APIs. The overlay now exposes its in-memory queue through `wb_app_proposals()` for the Garlic tool dispatcher. Ctrl+R opens a review screen with the selected proposal's captured diff and reason; D-pad/arrow keys move through the queue, Enter applies after a second confirmation, Square discards after a second confirmation, and Circle returns. Mouse double-click confirmation is also wired for Apply and Discard. The review queue can be populated by the host-tested dispatcher API, but the model-turn loop is not yet wired to call it. Update apply revalidates the captured original bytes through the workspace replacement routine and writes a backup before atomic replacement. Create apply uses descriptor-relative `openat()` traversal with `O_NOFOLLOW` for parent components and `O_CREAT|O_EXCL|O_NOFOLLOW` for the destination, so it refuses existing files and does not follow symlinks. Both apply APIs are callable only by the application layer; no model tool is connected to them. Host tests cover stale update rejection, successful update + backup, successful create, and create collision. These APIs are not yet wired to a PS4 review/confirmation screen, and PS4 SDK/runtime support for the descriptor flags still needs a target build check.

## Initial limits

These are conservative application limits, not Garlic API limits; make them configurable after device testing.

- Maximum single text excerpt: 64 KiB.
- Maximum extracted text per file per task: 256 KiB.
- Maximum files in one task bundle: 32.
- Maximum total extracted text before token budgeting: 512 KiB.
- Maximum proposed output file size: 1 MiB per file in the first release.
- Large files: chunk by line or byte range, with stable file identity and offsets.
- Directory traversal: bounded depth and bounded entry count.

The final request must be sized by token budget, not byte count alone. Tool schemas, system instructions, user prompt, history, excerpts, and generated output all share Garlic's context window.

## AI tool behavior

The model can:
- list files within the selected workspace;
- read bounded text ranges;
- search text in eligible text files;
- propose a new file;
- propose a replacement or patch for an existing file;
- deletion is not exposed as an AI tool yet; it remains out of the initial allowlist until a dedicated delete-proposal and recovery path exists.

The model cannot:
- choose or change the workspace root;
- access arbitrary absolute paths;
- escape the workspace through `..`, symlinks, or archive paths;
- execute shell commands or binaries;
- silently overwrite or delete files;
- access console system, title, save-data, or other applications' private data.

## Output and provenance

Every proposed output records:
- task ID and timestamp;
- source file paths and content hashes;
- model/backend identity reported by Garlic;
- requested operation;
- proposed content hash;
- user decision;
- applied output path and backup path, if approved.

Export should support:
- a folder containing the finished files;
- a ZIP of the finished files;
- a patch/diff bundle for source-code tasks.

Never label a result as verified unless the relevant parser, validator, or allowlisted test actually ran and passed.
