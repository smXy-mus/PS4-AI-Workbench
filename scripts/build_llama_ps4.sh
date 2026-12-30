#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
TOOLCHAIN="$(printenv GARLIC_TOOLCHAIN || printf '%s' "$ROOT/toolchain")"
OO="$TOOLCHAIN/OpenOrbis/PS4Toolchain"
ZIG="$TOOLCHAIN/zig/zig"
LLAMA_SOURCE="$(printenv LLAMA_CPP_SOURCE_DIR || printf '%s' "$ROOT/vendor/llama.cpp")"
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

for required in "$ZIG" "$OO/include" "$OO/lib" "$OO/link.x" "$LLAMA_SOURCE/CMakeLists.txt"; do
    if [[ ! -e "$required" ]]; then
        echo "Missing PS4 GGUF build prerequisite: $required" >&2
        exit 2
    fi
done

mkdir -p "$WRAPPERS"
cat > "$WRAPPERS/zig-cc" <<EOF
#!/usr/bin/env sh
exec "$ZIG" cc -target x86_64-freebsd-none -march=btver2 -O2 -fPIC -funwind-tables -fno-stack-protector -fshort-wchar -nostdinc -isystem "$OO/include" "\$@"
EOF
cat > "$WRAPPERS/zig-cxx" <<EOF
#!/usr/bin/env sh
exec "$ZIG" c++ -target x86_64-freebsd-none -march=btver2 -O2 -fPIC -funwind-tables -fno-stack-protector -fshort-wchar -isystem "$OO/include" "\$@"
EOF
cat > "$WRAPPERS/zig-ar" <<EOF
#!/usr/bin/env sh
exec "$ZIG" ar "\$@"
EOF
cat > "$WRAPPERS/zig-ranlib" <<EOF
#!/usr/bin/env sh
exec "$ZIG" ranlib "\$@"
EOF
chmod +x "$WRAPPERS/zig-cc" "$WRAPPERS/zig-cxx" "$WRAPPERS/zig-ar" "$WRAPPERS/zig-ranlib"

cmake -S "$ROOT" -B "$BUILD" \
    -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/ps4-openorbis-toolchain.cmake" \
    -DWB_PS4_CC="$WRAPPERS/zig-cc" \
    -DWB_PS4_CXX="$WRAPPERS/zig-cxx" \
    -DWB_PS4_AR="$WRAPPERS/zig-ar" \
    -DWB_PS4_RANLIB="$WRAPPERS/zig-ranlib" \
    -DWB_PS4_SYSROOT="$OO" \
    -DLLAMA_CPP_SOURCE_DIR="$LLAMA_SOURCE" \
    -DBUILD_TESTING=OFF \
    -DCMAKE_BUILD_TYPE=Release

JOBS="$(printenv BUILD_JOBS || printf '2')"
cmake --build "$BUILD" --parallel "$JOBS" --target workbench_llama_backend
find "$BUILD" -type f -name '*.a' -print | sort
