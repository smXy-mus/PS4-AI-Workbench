# PS4 model download slice

This branch now has a first native PS4 HTTPS downloader in
`src/ai/workbench_model_download_ps4.c`.

## Implemented

- Uses the OpenOrbis `SceNet`, `SceSsl`, and `SceHttp` APIs.
- Accepts HTTPS URLs only.
- Leaves platform TLS certificate verification enabled; it does not install the
  insecure SSL callback used by the upstream demonstration sample.
- Writes to `/data/ai-workbench/models/<filename>.part`.
- Sends an HTTP `Range: bytes=N-` request when a partial file exists.
- Appends only for HTTP 206. If the server ignores Range and returns HTTP 200,
  restarts the file instead of corruptly appending a full response.
- Checks an optional exact expected byte count, validates the GGUF magic,
  flushes the file, and renames it atomically after successful completion.
- Exposes a progress callback for a future Model Manager screen.

## Not yet complete / not claimed

- No UI wiring or startup model-selection flow yet.
- No pinned model artifact URLs, exact sizes, or SHA-256 digests have been
  accepted. GGUF magic and byte-count checks are not cryptographic integrity
  verification. The catalog's current sizes are estimates and must not be
  passed as exact expected sizes.
- No live PS4 network test has been run. OpenOrbis headers and the upstream
  `net_http` sample establish the API surface, but console behavior still
  needs validation.
- Redirect, HTTP 416 recovery, cancellation, retries/backoff, and disk-space
  preflight need additional handling before production use.
- The downloader is not yet copied into Garlic's overlay or linked into the
  beta PKG. It is an isolated first implementation slice.

The upstream sample uses a permissive SSL callback. This implementation
intentionally does not copy that behavior; default certificate validation must
remain enabled for model downloads.
