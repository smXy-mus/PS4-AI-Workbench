#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
TOOLCHAIN="$(printenv GARLIC_TOOLCHAIN || printf '%s' "$ROOT/toolchain")"
OO="$TOOLCHAIN/OpenOrbis/PS4Toolchain"
CC="${PS4_CLANG:-clang-18}"
CXX="${PS4_CLANGXX:-clang++-18}"
AR="${PS4_AR:-llvm-ar-18}"
RANLIB="${PS4_RANLIB:-llvm-ranlib-18}"
LLAMA_SOURCE="$(printenv LLAMA_CPP_SOURCE_DIR || printf '%s' "$ROOT/vendor/llama.cpp")"
MBEDTLS_SOURCE="$(printenv MBEDTLS_SOURCE_DIR || printf '%s' "$ROOT/vendor/mbedtls")"
CURL_SOURCE="$(printenv CURL_SOURCE_DIR || printf '%s' "$ROOT/vendor/curl")"
EXPECTED_CURL_REV="57495c64871d18905a0941db9196ef90bafe9a29"
BUILD="$ROOT/build/llama-ps4"
WRAPPERS="$BUILD/wrappers"

if git -C "$LLAMA_SOURCE" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
    ACTUAL_LLAMA_REV="$(git -C "$LLAMA_SOURCE" rev-parse HEAD)"
    EXPECTED_LLAMA_REV="7bbd213072979b31829186d401fdfd8bd917e655"
    if [[ "$ACTUAL_LLAMA_REV" != "$EXPECTED_LLAMA_REV" ]]; then
        echo "Wrong llama.cpp revision: expected $EXPECTED_LLAMA_REV, got $ACTUAL_LLAMA_REV" >&2
        exit 3
    fi
else
    echo "llama.cpp must be a Git checkout at the pinned revision." >&2
    exit 3
fi

if git -C "$CURL_SOURCE" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
    ACTUAL_CURL_REV="$(git -C "$CURL_SOURCE" rev-parse HEAD)"
    if [[ "$ACTUAL_CURL_REV" != "$EXPECTED_CURL_REV" ]]; then
        echo "Wrong curl revision: expected $EXPECTED_CURL_REV, got $ACTUAL_CURL_REV" >&2
        exit 3
    fi
else
    echo "curl must be a Git checkout at the pinned revision." >&2
    exit 3
fi

for required in "$(command -v "$CC" || true)" "$(command -v "$CXX" || true)" "$(command -v "$AR" || true)" "$(command -v "$RANLIB" || true)" "$OO/include" "$OO/include/c++/v1" "$OO/lib" "$OO/link.x" "$LLAMA_SOURCE/CMakeLists.txt" "$MBEDTLS_SOURCE/CMakeLists.txt" "$CURL_SOURCE/CMakeLists.txt"; do
    if [[ ! -e "$required" ]]; then
        echo "Missing PS4 GGUF build prerequisite: $required" >&2
        exit 2
    fi
done

mkdir -p "$WRAPPERS" "$BUILD/compat"
cat > "$BUILD/compat/pthread_np.h" <<'EOF'
#ifndef WB_OPENORBIS_PTHREAD_NP_H
#define WB_OPENORBIS_PTHREAD_NP_H
/* OpenOrbis does not expose FreeBSD pthread_np affinity extensions.
 * llama.cpp only includes this header on FreeBSD; its affinity calls are
 * compiled in the Linux-specific branch, so an empty compatibility header
 * is sufficient for this CPU-only target. */
#endif
EOF
cat > "$WRAPPERS/ps4-cc" <<EOF
#!/usr/bin/env sh
exec "$CC" --target=x86_64-pc-freebsd12-elf -O2 -fPIC -funwind-tables -fno-stack-protector -fshort-wchar -D_GNU_SOURCE -isystem "$BUILD/compat" -isysroot "$OO" -isystem "$OO/include" "\$@"
EOF
cat > "$WRAPPERS/ps4-cxx" <<EOF
#!/usr/bin/env sh
exec "$CXX" --target=x86_64-pc-freebsd12-elf -O2 -fPIC -funwind-tables -fno-stack-protector -fshort-wchar -D_GNU_SOURCE -nostdinc++ -isysroot "$OO" -isystem "$OO/include/c++/v1" -isystem "$OO/include" "\$@"
EOF
cat > "$WRAPPERS/ps4-ar" <<EOF
#!/usr/bin/env sh
exec "$AR" "\$@"
EOF
cat > "$WRAPPERS/ps4-ranlib" <<EOF
#!/usr/bin/env sh
exec "$RANLIB" "\$@"
EOF
chmod +x "$WRAPPERS/ps4-cc" "$WRAPPERS/ps4-cxx" "$WRAPPERS/ps4-ar" "$WRAPPERS/ps4-ranlib"

cmake -S "$ROOT" -B "$BUILD" \
    -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/ps4-openorbis-toolchain.cmake" \
    -DWB_PS4_CC="$WRAPPERS/ps4-cc" \
    -DWB_PS4_CXX="$WRAPPERS/ps4-cxx" \
    -DWB_PS4_AR="$WRAPPERS/ps4-ar" \
    -DWB_PS4_RANLIB="$WRAPPERS/ps4-ranlib" \
    -DWB_PS4_SYSROOT="$OO" \
    -DLLAMA_CPP_SOURCE_DIR="$LLAMA_SOURCE" \
    -DMBEDTLS_SOURCE_DIR="$MBEDTLS_SOURCE" \
    -DCURL_SOURCE_DIR="$CURL_SOURCE" \
    -DBUILD_TESTING=OFF \
    -DCMAKE_BUILD_TYPE=Release

JOBS="$(printenv BUILD_JOBS || printf '2')"
# Cross-compile the backend and compile the adapter probe. The final Garlic
# package build is responsible for the platform-specific executable link.
cmake --build "$BUILD" --parallel "$JOBS" --target workbench_llama_backend workbench_llama_backend_smoke workbench_https_transport
find "$BUILD" -type f \( -name '*.a' -o -name '*.o' \) -print | sort
