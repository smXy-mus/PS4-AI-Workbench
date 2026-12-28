#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
UPSTREAM="$ROOT/vendor/garlic-llm"
CHAT="$UPSTREAM/chat"

if [[ ! -f "$UPSTREAM/build_chat.py" || ! -d "$CHAT" ]]; then
  echo "Pinned Garlic source is missing. Run scripts/bootstrap_garlic.sh first." >&2
  exit 2
fi

for name in workspace_c.h workspace_c.c; do
  src="$ROOT/src/workspace/$name"
  dst="$CHAT/$name"
  if [[ -e "$dst" ]] && ! cmp -s "$src" "$dst"; then
    echo "Refusing to overwrite a different upstream file: $dst" >&2
    exit 3
  fi
  cp "$src" "$dst"
done

printf '%s\n' "PS4 AI Workbench overlay: C99 sandboxed workspace filesystem" \
  "Workbench source revision: $(git -C "$ROOT" rev-parse HEAD 2>/dev/null || echo unknown)" \
  "Garlic base revision: $(git -C "$UPSTREAM" rev-parse HEAD)" > "$CHAT/WORKBENCH_OVERLAY.txt"

echo "Workbench filesystem module copied into Garlic chat/."
echo "build_chat.py includes chat/*.c automatically; build the 27B target with:"
echo "  cd vendor/garlic-llm && python build_chat.py --27b"
echo "This module is compiled into the app but is not yet connected to the UI or model tool dispatcher."
