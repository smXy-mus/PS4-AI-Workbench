#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DEST="$ROOT/vendor/garlic-llm"
UPSTREAM="https://github.com/leonardo-alegria/garlic-llm.git"
PIN="6b7dee70698a2dd21d0e9509316a23bff6e1557c"

if ! command -v git >/dev/null 2>&1; then
  echo "git is required" >&2
  exit 1
fi

if [[ -e "$DEST" ]]; then
  if [[ ! -d "$DEST/.git" ]]; then
    echo "Refusing to overwrite $DEST (it exists but is not a Git checkout)." >&2
    exit 2
  fi
  git -C "$DEST" fetch --depth 1 origin "$PIN"
else
  mkdir -p "$(dirname "$DEST")"
  git clone --no-checkout --filter=blob:none "$UPSTREAM" "$DEST"
  git -C "$DEST" fetch --depth 1 origin "$PIN"
fi

git -C "$DEST" checkout --detach "$PIN"
ACTUAL="$(git -C "$DEST" rev-parse HEAD)"
if [[ "$ACTUAL" != "$PIN" ]]; then
  echo "Pinned source mismatch: expected $PIN, got $ACTUAL" >&2
  exit 3
fi

echo "Garlic source pinned at $ACTUAL"
echo "Source location: $DEST"
echo "No model weights or PKG files were downloaded."

# The pinned Garlic source references these two libraries from chat/report.c,
# but the pinned upstream tree does not ship its third_party directory.
THIRD_PARTY="$ROOT/third_party"
for required in \
  "$THIRD_PARTY/sdefl/sdefl.h" \
  "$THIRD_PARTY/qrcodegen/qrcodegen.h" \
  "$THIRD_PARTY/qrcodegen/qrcodegen.c"; do
  if [[ ! -s "$required" ]]; then
    echo "Missing vendored dependency: $required" >&2
    exit 4
  fi
done
mkdir -p "$DEST/third_party/sdefl" "$DEST/third_party/qrcodegen"
cp "$THIRD_PARTY/sdefl/sdefl.h" "$DEST/third_party/sdefl/sdefl.h"
cp "$THIRD_PARTY/qrcodegen/qrcodegen.h" "$DEST/third_party/qrcodegen/qrcodegen.h"
cp "$THIRD_PARTY/qrcodegen/qrcodegen.c" "$DEST/third_party/qrcodegen/qrcodegen.c"
echo "Restored pinned sdefl and Nayuki qrcodegen dependencies."
bash "$ROOT/scripts/apply_garlic_workbench.sh"
echo "Review docs/UPSTREAM_PORT.md before changing upstream files."
