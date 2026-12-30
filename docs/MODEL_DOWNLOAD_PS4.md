# PS4 model downloads

The built-in catalog pins two GGUF artifacts to immutable Hugging Face revisions:

| Model | Exact file size | Quantization |
|---|---:|---|
| Qwen3-4B-Instruct-2507 | 2,497,278,784 bytes | Q4_K_M |
| DeepSeek-Coder-6.7B-Instruct | 4,082,888,000 bytes | Q4_K_M |

The service entry point is `wb_model_download_catalog(model_id, progress, user)`. It uses HTTPS with platform certificate verification enabled, resumes partial transfers with HTTP Range, and stores files under `/data/ai-workbench/models`. A completed file is accepted only after exact-size validation, GGUF magic validation, and SHA-256 verification. A verified existing file is reused. Interrupted transfers retain their `.part` file.

Pinned artifact metadata:
- Qwen revision `f2bcc9ea86abdd9e576d83e1c9e350ce7c893ebc`, SHA-256 `e0cf720a7bf6e7c1d48e47a8c09021787f2714c4e9a28bea9b4160d824976046`.
- DeepSeek revision `a10eb4449281f900bac2ef11e5f12f5f15c2fe04`, SHA-256 `0ed96b7f16d0d35b1771473d75586c50ab4359d9a3c905366ae613912c89d890`.

## Limits still open

This is the native download/verification service layer, not yet a finished Model Manager screen. UI controls, visible progress, and cancellation are not wired. Hugging Face redirect/Xet delivery and interrupted-transfer recovery require live PS4 testing. The GGUF runtime adapter is separate; successful download does not prove either model can load on the console. DeepSeek 6.7B may exceed practical memory limits. Downloading both uses about 6.58 GB before runtime overhead.

Garlic's bundled 27B model uses a different native format and cannot load these GGUF files.
