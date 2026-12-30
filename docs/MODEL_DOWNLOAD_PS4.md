# PS4 model download slice

The branch contains a native HTTPS downloader in
src/ai/workbench_model_download_ps4.c. It is compiled into the Garlic overlay
and linked with SceHttp / SceSsl, but it is not yet exposed in the UI.

## Implemented

- Uses OpenOrbis SceNet, SceSsl, and SceHttp.
- Accepts HTTPS URLs only and leaves platform TLS certificate verification on.
- Writes opaque assets to /data/ai-workbench/models/<filename>.part.
- Resumes with HTTP Range and appends only on HTTP 206; if the server returns
  HTTP 200, it restarts rather than appending a second copy.
- Checks an optional exact byte count, flushes and fsyncs the file, then
  atomically renames it.
- Exposes a byte-progress callback for a future Model Manager screen.

## Important Garlic compatibility finding

Garlic LLM 1.23 does not use GGUF as its runtime weight file. Its 27B model
is loaded from a model folder containing bonsai-2.5-27b-t1.bin and model.idx;
the folder is installed under /data/garlic/models/<folder>/. The documented
payload is about 5.64 GiB. The 9B uses a different custom format and file layout.

The public Hugging Face repository currently publishes complete Garlic PKG
files (including the model) rather than a standalone 27B .bin file. The
official 27B 1.23 package is about 6.8 GB. Its published SHA-256 is
20fa5f4f2b16d8256fcd9c63a2fb250ff9965bb45a7d30f5e0dd797558724d0c.
The package is not the same thing as a standalone model download.

Therefore this downloader is deliberately format-agnostic: it no longer
rejects Garlic's custom .bin file because it lacks the GGUF magic. However,
it only stores a downloaded file in the Workbench asset directory. It does
not extract the model from a PKG, create Garlic's required model folder or
model.idx, validate the model's internal structure, or register it with the
Garlic loader. Do not present it as a working Garlic model installer.

## Not yet complete / not claimed

- No pinned standalone model URL, exact file size, or SHA-256 for the 27B
  .bin has been integrated.
- No cryptographic digest validation; an exact byte count is not proof of
  integrity.
- No UI wiring, model-folder importer, model selection, or startup integration.
- Redirect handling, HTTP 416 recovery, cancellation, retries/backoff, and
  disk-space preflight still need work.
- No live PS4 network or firmware 14.05 test has been run.

## Upstream references

- Garlic source and model-folder instructions:
  https://github.com/leonardo-alegria/garlic-llm
- Official model/package repository:
  https://huggingface.co/garlic-llm/garlic-llm-ps4
