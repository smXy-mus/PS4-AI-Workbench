# Workspace and operation safety

## Workspace boundary

All file operations must resolve paths against a selected workspace root. Reject:
- absolute paths supplied by an AI response;
- parent traversal that escapes the workspace;
- symlink or equivalent path escapes where the platform exposes them;
- writes to system, title, save-data, or application areas unless a future explicit feature is reviewed and designed.

## Change review

AI-generated changes are proposals, not commands. The current proposal queue is in-memory only and does not apply changes. Before any apply path is enabled, every multi-file change must show:
- affected paths;
- additions and deletions;
- a preview of each diff;
- estimated backup size;
- explicit Apply and Reject actions.

No hidden or automatic apply mode in the initial release.

## Backups and rollback

Before replacing a file, create a recoverable backup in the workspace's history area. Record timestamps, operation IDs, original hashes, and resulting hashes. If the platform cannot guarantee atomic replacement, use a temporary file and verify before finalizing.

## Task runner

The initial task runner supports only named, allowlisted actions registered by the application. Do not expose an unrestricted shell to the model. Show command, working directory, and expected effects before execution.

## Network and AI

Core file editing must work offline. Network access is opt-in and limited to a configured AI endpoint. Never transmit workspace contents without a visible user-initiated request.
