# Local model catalog — Qwen 4B + DeepSeek Coder

## Decision

The Workbench now has two built-in *model profiles* in its host-side catalog. The application is intended to load **one model at a time** through the shared local GGUF runtime. This does not embed either model's weights and does not yet constitute a working inference adapter or PS4 build.

| Profile ID | Model | Role | GGUF quantization | Approximate file size | Initial context |
|---|---|---|---|---:|---:|
| `qwen3-4b-instruct-2507` | Qwen3-4B-Instruct-2507 | General assistant + coding | Q4_K_M | 2.5 GB | 4K |
| `deepseek-coder-6.7b-instruct` | DeepSeek-Coder-6.7B-Instruct | Coding specialist | Q4_K_M | 3.8 GB | 4K |

The sizes are planning estimates, not pinned artifact sizes or integrity checks. The loader must verify the exact file size and SHA-256 for the selected GGUF before loading.

## Candidate sources and licensing

### Qwen3-4B-Instruct-2507

- Upstream model: [Qwen/Qwen3-4B-Instruct-2507](https://huggingface.co/Qwen/Qwen3-4B-Instruct-2507)
- GGUF candidate: [unsloth/Qwen3-4B-Instruct-2507-GGUF](https://huggingface.co/unsloth/Qwen3-4B-Instruct-2507-GGUF)
- Candidate file: `Qwen3-4B-Instruct-2507-Q4_K_M.gguf`
- Upstream model license: Apache-2.0. The GGUF conversion is a modified/quantized artifact; retain the required license and modification notices with the model.
- This is the general Instruct model, not a coder-only fine-tune. It is the primary general assistant candidate.

### DeepSeek-Coder-6.7B-Instruct

- Upstream model: [deepseek-ai/deepseek-coder-6.7b-instruct](https://huggingface.co/deepseek-ai/deepseek-coder-6.7b-instruct)
- GGUF candidate: [tensorblock/deepseek-coder-6.7b-instruct-GGUF](https://huggingface.co/tensorblock/deepseek-coder-6.7b-instruct-GGUF)
- Candidate file: `deepseek-coder-6.7b-instruct-Q4_K_M.gguf`
- The upstream card states that the model is subject to the separate DeepSeek Model License and supports commercial use. Review and ship the model license text with any redistributed weights; do not infer that the code repository's MIT license covers the weights.
- This is a coding-specialist comparison model. Its larger file and runtime footprint make it a secondary PS4 candidate.

## Runtime and safety constraints

- Exactly one model may be resident at a time. Switching models must unload the active runtime before opening another model.
- Model weights remain external to the Git repository and PKG. The user selects a local GGUF path; no cloud inference, remote model server, or automatic download is part of normal operation.
- Both profiles start at 4K context as a conservative *test setting*, not a measured PS4 guarantee.
- Benchmark 2K, 4K, and 8K contexts on the host, then on the console. Record peak resident memory, load time, tokens/sec, and cancellation behavior.
- Admission control must account for model tensors, KV cache, compute buffers, UI/workspace memory, and a system safety reserve.
- Do not enable both runtimes simultaneously and do not replace Garlic until host inference, PS4 cross-build, and device acceptance gates pass.

## Implementation status

- [x] Add immutable C model catalog with stable profile IDs and candidate metadata.
- [x] Add host unit tests for catalog lookup, bounds, role flags, and candidate ordering/size estimates.
- [ ] Connect catalog selection to the model picker UI.
- [ ] Implement the llama.cpp GGUF adapter behind `WbModelBackendOps`.
- [ ] Run actual host inference with both exact GGUF artifacts.
- [ ] Pin exact artifact revisions, byte sizes, SHA-256 hashes, and license files.
- [ ] Cross-build and test on PS4 Slim.
- [ ] Measure whether DeepSeek 6.7B is practical on the console.

The catalog is metadata only: it does not download, validate, load, or execute either model yet.
