#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
LLAMA_REPO="${LLAMA_CPP_REPO:-https://github.com/ggml-org/llama.cpp.git}"
LLAMA_REV="7bbd213072979b31829186d401fdfd8bd917e655"
SOURCE_DIR="${ROOT}/vendor/llama.cpp"
BUILD_DIR="${ROOT}/build/llama-host"

if [[ ! -d "${SOURCE_DIR}/.git" ]]; then
    mkdir -p "$(dirname "${SOURCE_DIR}")"
    git clone --recurse-submodules "${LLAMA_REPO}" "${SOURCE_DIR}"
fi

git -C "${SOURCE_DIR}" fetch --tags origin "${LLAMA_REV}"
git -C "${SOURCE_DIR}" checkout --detach "${LLAMA_REV}"
git -C "${SOURCE_DIR}" submodule update --init --recursive

cmake -S "${SOURCE_DIR}" -B "${BUILD_DIR}" \
    -DCMAKE_BUILD_TYPE=Release \
    -DGGML_NATIVE=OFF \
    -DGGML_SSE42=OFF \
    -DGGML_AVX=OFF \
    -DGGML_AVX2=OFF \
    -DGGML_BMI2=OFF \
    -DGGML_FMA=OFF \
    -DGGML_F16C=OFF \
    -DGGML_LLAMAFILE=OFF \
    -DGGML_OPENMP=OFF \
    -DGGML_CUDA=OFF \
    -DGGML_METAL=OFF \
    -DGGML_VULKAN=OFF \
    -DGGML_SYCL=OFF \
    -DLLAMA_BUILD_TESTS=OFF \
    -DLLAMA_BUILD_EXAMPLES=OFF \
    -DLLAMA_BUILD_APP=OFF \
    -DLLAMA_BUILD_SERVER=ON

cmake --build "${BUILD_DIR}" --config Release --parallel "${BUILD_JOBS:-2}" --target llama-cli
"${BUILD_DIR}/bin/llama-cli" --version
