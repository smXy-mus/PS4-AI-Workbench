# PS4 model downloads

The built-in catalog pins two GGUF artifacts to immutable Hugging Face revisions:

| Model | Exact file size | Quantization |
|---|---:|---|
| Qwen3-4B-Instruct-2507 | 2,497,278,784 bytes | Q4_K_M |
| DeepSeek-Coder-6.7B-Instruct | 4,082,888,000 bytes | Q4_K_M |

The service entry point is `wb_model_download_catalog(model_id, progress, user)`. It uses HTTPS with platform certificate verification enabled, resumes partial transfers with HTTP Range, and stores files under `/data/ai-workbench/models`. A completed file is accepted only after exact-size validation, GGUF magic validation, and SHA-256 verification. A verified existing file is reused. Interrupted transfers retain their `.part` file. Before the first request, it loads the pinned Mozilla CA bundle from `/app0/assets/cacert.pem` with `sceHttpsLoadCert`; the bundle is fetched at build time from FPKGi-OpenOrbis commit `7ce97b2917bdc95307ed273857f682b1982acb44` and checked against Git blob `4b694a502b526edd85a9c888b3ec72e6287437b4`. The CA bundle is packaged with the app, so runtime model downloads remain independent of external certificate-store paths. Certificate-chain and hostname verification remain enabled.

Pinned artifact metadata:
- Qwen revision `f2bcc9ea86abdd9e576d83e1c9e350ce7c893ebc`, SHA-256 `e0cf720a7bf6e7c1d48e47a8c09021787f2714c4e9a28bea9b4160d824976046`.
- DeepSeek revision `a10eb4449281f900bac2ef11e5f12f5f15c2fe04`, SHA-256 `0ed96b7f16d0d35b1771473d75586c50ab4359d9a3c905366ae613912c89d890`.

## Limits still open

The Model Manager UI and background transfer progress are wired. Cancellation is available from Model Manager with Square. It is cooperative between HTTP reads; the current `.part` file is retained so the next attempt can resume. A read already blocked inside the platform HTTP call may delay cancellation until that call returns. Hugging Face redirect/Xet delivery and interrupted-transfer recovery still require live PS4 testing. Automatic redirects are disabled: the downloader reads each 3xx `Location`, follows at most eight absolute HTTPS redirects, and creates a fresh Orbis connection/request for each endpoint. Relative redirects and any HTTP downgrade are rejected. Diagnostic output records only source and destination hostnames (never signed URL paths or query tokens), and records the hostname when `sceHttpSendRequest` fails. This makes the TLS endpoint identifiable without weakening certificate or hostname validation. Range headers are retained across redirects. `sceHttpGetAllResponseHeaders` is used to retrieve the redirect response headers; this path must be confirmed on the target firmware. The downloader uses a 1 MiB network pool and heap-backed 64 KiB transfer/checksum buffers to avoid the previous 4 KiB pool and large nested worker-stack allocations. The downloader also loads a pinned Mozilla CA bundle into the HTTP context before sending requests; missing (`-7`), malformed or oversized (`-8`), and `sceHttpsLoadCert` rejection (`-9`, with the native result shown in hexadecimal) have distinct diagnostics. This is a PS4 runtime change and still requires a real-console HTTPS test; a successful cross-build does not establish that the firmware accepts the loaded trust anchors. Model Manager now displays the downloader's numeric failure code; use it to distinguish HTTP initialization, transfer, cancellation, and verification failures. For a failure returned by `sceHttpSendRequest`, the downloader immediately calls `sceHttpGetLastErrno(req, &last_errno)` while the request still exists. If that query succeeds, the result is `-260000000 - (last_errno & 0x00ffffff)` for stage classification, while the full signed 32-bit `last_errno` is retained separately and displayed as eight hexadecimal digits (`0xXXXXXXXX`). This avoids losing the Orbis module/facility byte. If the query itself fails, the downloader falls back to preserving the low 24 bits of the raw `sceHttpSendRequest` result: `-250000000 - (send_result & 0x00ffffff)`, displayed as six hexadecimal digits. Send the exact hex code and label shown by the console. These are diagnostic values, not a diagnosis by themselves. These changes are source-level safeguards, not proof of a successful console transfer. The GGUF runtime adapter is separate; successful download does not prove either model can load on the console. DeepSeek 6.7B may exceed practical memory limits. Downloading both uses about 6.58 GB before runtime overhead.

Garlic's bundled 27B model uses a different native format and cannot load these GGUF files.


## Workbench UI and file-editing workflow

The Model Manager screen is connected to the native downloader. Open it from the assistant home screen with **Ctrl+M** (or click **Model manager**), select Qwen or DeepSeek, and press Cross. The transfer runs on a background thread so the UI remains responsive; byte progress is displayed. Only one model download may run at a time. Press Square to request cancellation; the partial `.part` file is retained for a later resume. A completed file is accepted only after the downloader's size, GGUF signature, and SHA-256 checks.

For workspace editing, open **Workspace** first. Put the text files to work on under `/data/workbench`. Return to the assistant and ask for the requested change. The agent is instructed to list and read relevant files, search references when useful, and stage complete file-change proposals rather than merely printing replacement code. Open Review with **Ctrl+R**, inspect the diff, then confirm Apply. Original files are not overwritten by the model's tool call itself.

The current file-tool limit is 64 KiB per text file. Binary files and larger files are not passed as text; the assistant must explain that limit rather than fabricate file contents. The proposal queue is bounded and changes remain staged until explicit user approval.

**Important:** the Qwen and DeepSeek entries are GGUF artifacts. The app now contains a llama.cpp GGUF backend and a Model Manager load path that verifies the downloaded file before loading it. However, no successful model download, GGUF load, or inference has yet been verified on a physical PS4; treat this path as experimental until tested on the target console. The file-editing tool loop is connected to the local GGUF agent path, but model tool-call compliance still requires real-model testing.


## TLS transport migration status

The native Orbis HTTPS path has been confirmed on a physical PS4 to fail during cipher-suite negotiation with `huggingface.co` (`0x80951D8A`). The next transport is being migrated to a bundled, pinned mbedTLS stack rather than disabling TLS checks. This commit adds a reproducible PS4 cross-build of mbedTLS 3.6.2 as the first migration stage. It does **not** yet switch model downloads to mbedTLS: the HTTP transport, redirect handling, Range resume, certificate verification, and SHA-256 checks must be integrated and tested before a replacement PKG is considered ready.
