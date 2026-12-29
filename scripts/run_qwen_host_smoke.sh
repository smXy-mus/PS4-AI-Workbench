#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
MODEL_PATH="${1:-}"
LLAMA_CLI="${LLAMA_CLI:-${ROOT}/build/llama-host/bin/llama-cli}"
CONTEXT_SIZE="${CONTEXT_SIZE:-2048}"
PREDICT_TOKENS="${PREDICT_TOKENS:-64}"

if [[ -z "${MODEL_PATH}" ]]; then
    echo "Usage: $0 /path/to/qwen2.5-coder-3b-instruct-q4_k_m.gguf" >&2
    echo "Optional: LLAMA_CLI=/path/to/llama-cli CONTEXT_SIZE=2048 PREDICT_TOKENS=64" >&2
    exit 2
fi

if [[ ! -r "${MODEL_PATH}" || ! -f "${MODEL_PATH}" ]]; then
    echo "Model file is not readable: ${MODEL_PATH}" >&2
    exit 2
fi

if [[ ! -x "${LLAMA_CLI}" ]]; then
    echo "llama-cli is not executable: ${LLAMA_CLI}" >&2
    echo "Build it first with scripts/build_llama_host.sh or set LLAMA_CLI." >&2
    exit 2
fi

MODEL_BYTES="$(wc -c < "${MODEL_PATH}" | tr -d '[:space:]')"
MODEL_SHA256="$(sha256sum "${MODEL_PATH}" | awk '{print $1}')"
echo "Model: ${MODEL_PATH}"
echo "Bytes: ${MODEL_BYTES}"
echo "SHA-256: ${MODEL_SHA256}"
echo "Context: ${CONTEXT_SIZE}"
echo "Prediction limit: ${PREDICT_TOKENS}"

exec "${LLAMA_CLI}" \
    --model "${MODEL_PATH}" \
    --conversation \
    --single-turn \
    --prompt "Reply with exactly: QWEN_HOST_SMOKE_OK" \
    --ctx-size "${CONTEXT_SIZE}" \
    --n-predict "${PREDICT_TOKENS}" \
    --temp 0 \
    --seed 42 \
    --simple-io \
    --no-display-prompt
