# Local model catalog — Qwen 4B + DeepSeek Coder

Two single-file GGUF profiles are pinned in the native catalog. Only one model should be resident at a time.

| ID | Model | Role | Quantization | Exact file size | Test context |
|---|---|---|---|---:|---:|
| `qwen3-4b-instruct-2507` | Qwen3-4B-Instruct-2507 | General assistant + coding | Q4_K_M | 2,497,278,784 bytes | 4K |
| `deepseek-coder-6.7b-instruct` | DeepSeek-Coder-6.7B-Instruct | Coding specialist | Q4_K_M | 4,082,888,000 bytes | 4K |

## Pinned downloads

- Qwen GGUF: [a-ivanovitch/Qwen3-4B-Instruct-2507-GGUF](https://huggingface.co/a-ivanovitch/Qwen3-4B-Instruct-2507-GGUF), revision `f2bcc9ea86abdd9e576d83e1c9e350ce7c893ebc`, SHA-256 `e0cf720a7bf6e7c1d48e47a8c09021787f2714c4e9a28bea9b4160d824976046`. Original Qwen license: Apache-2.0; preserve license and quantization notices.
- DeepSeek GGUF: [tensorblock/deepseek-coder-6.7b-instruct-GGUF](https://huggingface.co/tensorblock/deepseek-coder-6.7b-instruct-GGUF), revision `a10eb4449281f900bac2ef11e5f12f5f15c2fe04`, SHA-256 `0ed96b7f16d0d35b1771473d75586c50ab4359d9a3c905366ae613912c89d890`. The model is governed by the separate DeepSeek Model License.

The native downloader verifies exact size, GGUF magic, and SHA-256 before atomic installation. See [PS4 model downloads](MODEL_DOWNLOAD_PS4.md).

## Runtime limits

- Exactly one model resident at a time.
- 4K is a conservative test context, not a performance guarantee.
- Weights remain external to the PKG and Git repository.
- GGUF downloads do not make the files loadable; the llama.cpp backend remains separate from Garlic's custom runtime.
- DeepSeek 6.7B may exceed PS4's practical memory budget and must be benchmarked before being advertised as usable.

## Status

- [x] Immutable IDs and pinned artifact metadata.
- [x] Catalog download entry point.
- [x] HTTP Range resume for partial downloads.
- [x] Exact byte count, GGUF magic, and SHA-256 validation before install.
- [x] Portable SHA-256 known-answer test added.
- [ ] Model Manager UI, visible progress, and cancellation.
- [ ] Live Hugging Face redirect/Xet and network tests on PS4.
- [ ] GGUF runtime adapter and model memory acceptance.
