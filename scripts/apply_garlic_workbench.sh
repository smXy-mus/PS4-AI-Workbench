#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
UPSTREAM="$ROOT/vendor/garlic-llm"; CHAT="$UPSTREAM/chat"
if [[ ! -f "$UPSTREAM/build_chat.py" || ! -d "$CHAT" ]]; then echo "Pinned Garlic source is missing. Run scripts/bootstrap_garlic.sh first." >&2; exit 2; fi
bash "$ROOT/scripts/fetch_ca_bundle.sh"
copy_overlay(){ local src="$1" dst="$2" rel; rel="${dst#"$UPSTREAM"/}"; if [[ -e "$dst" ]] && ! cmp -s "$src" "$dst"; then if git -C "$UPSTREAM" ls-files --error-unmatch "$rel" >/dev/null 2>&1; then echo "Refusing to overwrite a tracked upstream file: $dst" >&2; exit 3; fi; fi; cp "$src" "$dst"; }
for f in workbench_model_backend.h workbench_model_backend.c workbench_llama_backend.h workbench_model_catalog.h workbench_model_catalog.c workbench_sha256.h workbench_sha256.c workbench_model_download_ps4.h workbench_model_download_ps4.c; do copy_overlay "$ROOT/src/ai/$f" "$CHAT/$f"; done
for f in workspace_c.h workspace_c.c proposals.h proposals.c diff.h diff.c; do copy_overlay "$ROOT/src/workspace/$f" "$CHAT/$f"; done
for f in workbench_tools.h workbench_tools.c workbench_agent_protocol.h workbench_agent_protocol.c workbench_agent_session.h workbench_agent_session.c workbench_local_sink.h workbench_local_sink.c; do copy_overlay "$ROOT/src/ai/$f" "$CHAT/$f"; done
copy_overlay "$ROOT/src/ai/tool_catalog.json" "$CHAT/assets/workbench_tools.json"
copy_overlay "$ROOT/assets/cacert.pem" "$CHAT/assets/cacert.pem"
for f in workbench_app.h workbench_app.c workbench_input_ps4.h workbench_input_ps4.c workbench_mouse_ps4.c workbench_ui_mouse.inc; do copy_overlay "$ROOT/src/ui/$f" "$CHAT/$f"; done
python3 "$ROOT/scripts/patch_garlic_main.py"
grep -q 'wb_model_download_catalog' "$CHAT/workbench_model_download_ps4.c"
grep -q 'curl_easy_perform' "$CHAT/workbench_model_download_ps4.c"
grep -q 'CURLOPT_SSL_VERIFYPEER' "$CHAT/workbench_model_download_ps4.c"
grep -q 'wb_sha256_final' "$CHAT/workbench_sha256.c"
grep -q 'wb_model_catalog_find' "$CHAT/workbench_model_catalog.c"
grep -q 'WB_TRANSPORT_LIB_DIR' "$UPSTREAM/build_chat.py"
python3 -m py_compile "$UPSTREAM/build_chat.py"
printf '%s\n' "Workbench overlay uses pinned libcurl/mbedTLS HTTPS with certificate validation and SHA-256 verification." > "$CHAT/WORKBENCH_OVERLAY.txt"
echo "Workbench overlay applied: verified model download core installed."
