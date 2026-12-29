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
copy_overlay "$ROOT/src/ai/workbench_model_download_ps4.h" "$CHAT/workbench_model_download_ps4.h"
copy_overlay "$ROOT/src/ai/workbench_model_download_ps4.c" "$CHAT/workbench_model_download_ps4.c"
copy_overlay "$ROOT/src/ai/tool_catalog.json" "$CHAT/assets/workbench_tools.json"
copy_overlay "$ROOT/src/ui/workbench_app.h" "$CHAT/workbench_app.h"
copy_overlay "$ROOT/src/ui/workbench_app.c" "$CHAT/workbench_app.c"
copy_overlay "$ROOT/src/ui/workbench_input_ps4.h" "$CHAT/workbench_input_ps4.h"
copy_overlay "$ROOT/src/ui/workbench_input_ps4.c" "$CHAT/workbench_input_ps4.c"
copy_overlay "$ROOT/src/ui/workbench_mouse_ps4.c" "$CHAT/workbench_mouse_ps4.c"
copy_overlay "$ROOT/src/ui/workbench_ui_mouse.inc" "$CHAT/workbench_ui_mouse.inc"

python3 "$ROOT/scripts/patch_garlic_main.py"

# The downloader calls SceHttp/SceSsl directly. Keep this patch idempotent.
python3 - "$UPSTREAM/build_chat.py" <<'PY'
import pathlib, sys
p = pathlib.Path(sys.argv[1])
s = p.read_text(encoding="utf-8")
old_candidates = [
    '"-lSceSystemService", "-lSceNet", "-lSceKeyboard"]',
    '"-lSceSystemService", "-lSceNet"]',
]
new = '"-lSceSystemService", "-lSceNet", "-lSceKeyboard", "-lSceHttp", "-lSceSsl"]'
if new not in s:
    matches = [candidate for candidate in old_candidates if candidate in s]
    if len(matches) != 1:
        raise SystemExit("Cannot safely add SceHttp/SceSsl link libraries to pinned build_chat.py")
    s = s.replace(matches[0], new, 1)
    p.write_text(s, encoding="utf-8")
PY


grep -q '#define API_LOCAL_FD' "$CHAT/api.h"
grep -q 'api_local_capture_begin' "$CHAT/api.c"
test -f "$CHAT/workbench_local_sink.h"
test -f "$CHAT/workbench_local_sink.c"
grep -q 'api_local_complete' "$CHAT/api_run.inc"
grep -q 'job.fd = API_LOCAL_FD' "$CHAT/api_run.inc"
grep -q 'api_job(&job)' "$CHAT/api_run.inc"
grep -q 'api_local_cancelled_flag' "$CHAT/api_run.inc"
grep -q 'wb_run_local_agent_task' "$CHAT/api_run.inc"
grep -q 'wb_agent_session_run' "$CHAT/api_run.inc"
grep -q 'wb_agent_execute_reply' "$CHAT/api_run.inc"
grep -Fq 'const char *tools_json = "[]"' "$CHAT/api_run.inc"
grep -q 'config.dispatch = (workspace && proposals) ? wb_local_agent_dispatch : NULL;' "$CHAT/api_run.inc"
grep -q '#include "workbench_local_sink.h"' "$CHAT/main.c"
grep -q 'wb_run_local_agent_task(wb_task)' "$CHAT/main.c"
grep -q 'sceHttpCreateRequestWithURL' "$CHAT/workbench_model_download_ps4.c"
grep -q '"-lSceHttp", "-lSceSsl"' "$UPSTREAM/build_chat.py"
if grep -q 'start_turn(wb_task)' "$CHAT/main.c"; then
  echo "Workbench task regressed to Garlic plain chat; refusing overlay." >&2
  exit 4
fi

printf '%s\n' "PS4 AI Workbench overlay: workspace filesystem + native explorer UI" \
  "PS4 HTTPS model downloader compiled into the app (UI integration pending)" \
  "Workbench source revision: $(git -C "$ROOT" rev-parse HEAD 2>/dev/null || echo unknown)" \
  "Garlic base revision: $(git -C "$UPSTREAM" rev-parse HEAD)" > "$CHAT/WORKBENCH_OVERLAY.txt"

echo "Workbench overlay applied: native UI, workspace, and HTTPS downloader."
echo "The downloader is not yet exposed in the UI; see docs/MODEL_DOWNLOAD_PS4.md."
