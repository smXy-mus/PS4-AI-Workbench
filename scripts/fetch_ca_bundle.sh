#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CA_COMMIT="7ce97b2917bdc95307ed273857f682b1982acb44"
CA_BLOB_SHA="4b694a502b526edd85a9c888b3ec72e6287437b4"
CA_URL="https://raw.githubusercontent.com/Unrealisedd/FPKGi-OpenOrbis/${CA_COMMIT}/assets/cacert.pem"
DEST="$ROOT/assets/cacert.pem"
TMP="$DEST.tmp"

mkdir -p "$ROOT/assets"
if [[ -s "$DEST" ]] && [[ "$(git hash-object "$DEST")" == "$CA_BLOB_SHA" ]]; then
  echo "Pinned Mozilla CA bundle already verified."
  exit 0
fi
rm -f "$TMP"
curl -fL --retry 3 --retry-delay 2 "$CA_URL" -o "$TMP"
actual="$(git hash-object "$TMP")"
if [[ "$actual" != "$CA_BLOB_SHA" ]]; then
  rm -f "$TMP"
  echo "CA bundle integrity mismatch: expected $CA_BLOB_SHA, got $actual" >&2
  exit 1
fi
mv "$TMP" "$DEST"
echo "Pinned Mozilla CA bundle verified: $CA_BLOB_SHA"
