#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
UPSTREAM="$ROOT/vendor/garlic-llm"
PINNED_GARLIC="6b7dee70698a2dd21d0e9509316a23bff6e1557c"
TOOLCHAIN="${GARLIC_TOOLCHAIN:-$UPSTREAM/toolchain}"
CONTENT_ID="IV0000-PSAI00029_00-PS4LOCALAICHAT29"
PKG="$UPSTREAM/build/chat/$CONTENT_ID.pkg"

if [[ ! -d "$UPSTREAM/.git" ]]; then
  bash "$ROOT/scripts/bootstrap_garlic.sh"
fi

actual="$(git -C "$UPSTREAM" rev-parse HEAD)"
if [[ "$actual" != "$PINNED_GARLIC" ]]; then
  echo "Garlic source mismatch: expected $PINNED_GARLIC, found $actual" >&2
  exit 2
fi

if [[ ! -x "$TOOLCHAIN/zig/zig" ]]; then
  echo "Missing Zig compiler: $TOOLCHAIN/zig/zig" >&2
  echo "Install the OpenOrbis/Zig toolchain or set GARLIC_TOOLCHAIN." >&2
  exit 3
fi
if [[ ! -d "$TOOLCHAIN/OpenOrbis/PS4Toolchain" ]]; then
  echo "Missing OpenOrbis PS4Toolchain: $TOOLCHAIN/OpenOrbis/PS4Toolchain" >&2
  exit 3
fi
if [[ ! -x "$TOOLCHAIN/OpenOrbis/PS4Toolchain/bin/linux/create-gp4" ||
      ! -x "$TOOLCHAIN/OpenOrbis/PS4Toolchain/bin/linux/PkgTool.Core" ]]; then
  echo "Missing Linux create-gp4 or PkgTool.Core in OpenOrbis toolchain." >&2
  exit 3
fi

# Build the pinned CPU-only GGUF runtime for the same OpenOrbis sysroot
# used by Garlic, then make its archives available to build_chat.py's final link.
if ! git -C "$ROOT/vendor/llama.cpp" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
  echo "Pinned llama.cpp checkout is missing; GGUF runtime cannot be linked." >&2
  exit 5
fi
GARLIC_TOOLCHAIN="$TOOLCHAIN" \
LLAMA_CPP_SOURCE_DIR="$ROOT/vendor/llama.cpp" \
CURL_SOURCE_DIR="$ROOT/vendor/curl" \
MBEDTLS_SOURCE_DIR="$ROOT/vendor/mbedtls" \
  bash "$ROOT/scripts/build_llama_ps4.sh"
export WB_GGUF_LIB_DIR="$ROOT/build/llama-ps4"
export WB_TRANSPORT_LIB_DIR="$ROOT/build/llama-ps4/lib"

bash "$ROOT/scripts/apply_garlic_workbench.sh"
(
  cd "$UPSTREAM"
  python3 build_chat.py --27b --test
)

if [[ ! -s "$PKG" ]]; then
  echo "Build command returned without the expected beta PKG: $PKG" >&2
  exit 4
fi

echo "Beta test package: $PKG"
sha256sum "$PKG"
echo "This is a 27B test-title package; model weights remain external."
