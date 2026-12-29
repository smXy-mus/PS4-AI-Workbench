#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
UPSTREAM="$ROOT/vendor/garlic-llm"
CHAT="$UPSTREAM/chat"

if [[ ! -f "$UPSTREAM/build_chat.py" || ! -d "$CHAT" ]]; then
  echo "Pinned Garlic source is missing. Run scripts/bootstrap_garlic.sh first." >&2
  exit 2
fi

copy_overlay() {
  local src="$1" dst="$2" rel
  rel="${dst#"$UPSTREAM"/}"
  if [[ -e "$dst" ]] && ! cmp -s "$src" "$dst"; then
    # Workbench filenames are reserved overlay paths. Refuse only if the
    # pinned upstream actually tracks a colliding path; otherwise refresh
    # our previous generated copy so repeated development builds work.
    if git -C "$UPSTREAM" ls-files --error-unmatch "$rel" >/dev/null 2>&1; then
      echo "Refusing to overwrite a tracked upstream file: $dst" >&2
      exit 3
    fi
  fi
  cp "$src" "$dst"
}

copy_overlay "$ROOT/src/workspace/workspace_c.h" "$CHAT/workspace_c.h"
copy_overlay "$ROOT/src/workspace/workspace_c.c" "$CHAT/workspace_c.c"
copy_overlay "$ROOT/src/workspace/proposals.h" "$CHAT/proposals.h"
copy_overlay "$ROOT/src/workspace/proposals.c" "$CHAT/proposals.c"
copy_overlay "$ROOT/src/workspace/diff.h" "$CHAT/diff.h"
copy_overlay "$ROOT/src/workspace/diff.c" "$CHAT/diff.c"
copy_overlay "$ROOT/src/ai/workbench_tools.h" "$CHAT/workbench_tools.h"
copy_overlay "$ROOT/src/ai/workbench_tools.c" "$CHAT/workbench_tools.c"
copy_overlay "$ROOT/src/ai/workbench_agent_protocol.h" "$CHAT/workbench_agent_protocol.h"
copy_overlay "$ROOT/src/ai/workbench_agent_protocol.c" "$CHAT/workbench_agent_protocol.c"
copy_overlay "$ROOT/src/ai/workbench_agent_session.h" "$CHAT/workbench_agent_session.h"
copy_overlay "$ROOT/src/ai/workbench_agent_session.c" "$CHAT/workbench_agent_session.c"
copy_overlay "$ROOT/src/ai/workbench_local_sink.h" "$CHAT/workbench_local_sink.h"
copy_overlay "$ROOT/src/ai/workbench_local_sink.c" "$CHAT/workbench_local_sink.c"
copy_overlay "$ROOT/src/ai/tool_catalog.json" "$CHAT/assets/workbench_tools.json"
copy_overlay "$ROOT/src/ui/workbench_app.h" "$CHAT/workbench_app.h"
copy_overlay "$ROOT/src/ui/workbench_app.c" "$CHAT/workbench_app.c"
copy_overlay "$ROOT/src/ui/workbench_input_ps4.h" "$CHAT/workbench_input_ps4.h"
copy_overlay "$ROOT/src/ui/workbench_input_ps4.c" "$CHAT/workbench_input_ps4.c"
copy_overlay "$ROOT/src/ui/workbench_mouse_ps4.c" "$CHAT/workbench_mouse_ps4.c"
copy_overlay "$ROOT/src/ui/workbench_ui_mouse.inc" "$CHAT/workbench_ui_mouse.inc"

python3 "$ROOT/scripts/patch_garlic_main.py"

# Fail closed if the in-process resident-model bridge was not applied.
grep -q '#define API_LOCAL_FD' "$CHAT/api.h"
grep -q 'api_local_capture_begin' "$CHAT/api.c"
test -f "$CHAT/workbench_local_sink.h"
test -f "$CHAT/workbench_local_sink.c"
grep -q 'wb_local_sink_write' "$CHAT/api.c"
grep -q 'api_local_complete' "$CHAT/api_run.inc"
grep -q 'wb_run_local_agent_task' "$CHAT/api_run.inc"
grep -q 'wb_agent_session_run' "$CHAT/api_run.inc"

printf '%s\n' "PS4 AI Workbench overlay: workspace filesystem + native explorer UI" \
  "Workbench source revision: $(git -C "$ROOT" rev-parse HEAD 2>/dev/null || echo unknown)" \
  "Garlic base revision: $(git -C "$UPSTREAM" rev-parse HEAD)" > "$CHAT/WORKBENCH_OVERLAY.txt"

echo "Workbench filesystem and explorer UI copied into Garlic chat/."
echo "Open the explorer with OPTIONS + TRIANGLE; close it with TRIANGLE."
echo "Browse folders with DS4 or USB keyboard arrows, Enter opens, Escape goes back, Square creates an empty file."
echo "USB keyboard shortcuts: Ctrl+Z/Ctrl+Y undo/redo in preview. USB mouse: pointer, wheel, click-to-select, double-click-to-open."
echo "Build the 27B target with: cd vendor/garlic-llm && python build_chat.py --27b"
echo "In-process Garlic inference and bounded tool loop are patched; overlay application is checked by CI, portable Workbench host tests pass, and Garlic/OpenOrbis PKG plus PS4 device/model validation remain pending."
