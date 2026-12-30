#!/usr/bin/env python3
"""Static contract checks for the in-process Garlic inference bridge.

Run after scripts/apply_garlic_workbench.sh has patched vendor/garlic-llm.
These checks complement the C host tests and PS4 cross-build; they do not
replace an on-console inference/cancellation test.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CHAT = ROOT / "vendor" / "garlic-llm" / "chat"


def read(name: str) -> str:
    path = CHAT / name
    if not path.is_file():
        raise SystemExit(f"missing patched Garlic file: {path}")
    return path.read_text(encoding="utf-8")


def function_body(source: str, signature: str) -> str:
    start = source.find(signature)
    if start < 0:
        raise SystemExit(f"missing function: {signature}")
    opening = source.find("{", start)
    if opening < 0:
        raise SystemExit(f"missing function body: {signature}")
    depth = 0
    for pos in range(opening, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:pos]
    raise SystemExit(f"unterminated function: {signature}")


api_h = read("api.h")
api_c = read("api.c")
api_run = read("api_run.inc")
main = read("main.c")

assert "#define API_LOCAL_FD (-2)" in api_h
send = function_body(api_c, "int api_send(int fd, const char* p, size_t n)")
assert send.find("fd == API_LOCAL_FD") < send.find("sceNetSend")
assert "wb_local_sink_write(&api_local_sink, p, n)" in send

gone = function_body(api_c, "int api_client_gone(int fd)")
assert gone.find("fd == API_LOCAL_FD") < gone.find("sceNetRecv")
assert "return 0;" in gone

assert "static int api_local_cancelled_flag;" in api_run
prompt_read = function_body(api_run, "static int api_read(int fd, int from, int to, float temp)")
assert "api_local_cancelled_flag = 1" in prompt_read
assert "api_chat_step(0)" in prompt_read

job = function_body(api_run, "static void api_job(ApiJob* job)")
assert "api_done(" not in job
assert "free(job->body)" not in job

local = function_body(api_run, "int api_local_complete(const char *request_json")
for required in (
    "ApiJob job;",
    "job.fd = API_LOCAL_FD;",
    "job.body = body;",
    "api_local_capture_begin(response_json, response_capacity)",
    "api_job(&job);",
    "api_local_capture_end(&written)",
    "wb_local_sink_strip_http_headers(response_json, response_capacity, &written)",
    "return !api_local_cancelled_flag;",
):
    assert required in local, f"local adapter missing: {required}"
for forbidden in ("sceNet", "sceHttp", "scePthread", "api_done(", "free(body)"):
    assert forbidden not in local, f"local adapter unexpectedly uses: {forbidden}"

assert "api_local_cancelled_flag = 1" in job
assert "api_chat_step(produced + think_n)" in job

assert "wb_run_local_agent_task(wb_task)" in main
assert "start_turn(wb_task)" not in main
assert "wb_garlic_model_ready = 0;" in main
assert "wb_app_toggle();" in main
assert "api_set_model(\"GGUF · Model Manager\")" in main
assert "engine_init(&eng" not in main
assert "model_choose();" not in main
assert "static void wb_run_local_agent_task(const char *task)" in api_run
assert "wb_agent_session_run(&config, answer, sizeof(answer), &rounds)" in api_run
assert "config.dispatch = (workspace && proposals) ? wb_local_agent_dispatch : NULL;" in api_run
assert "if (wb_app_model_ready())" in api_run
assert "wb_app_model_complete(task, gguf_answer, sizeof(gguf_answer), wb_local_agent_cancelled, NULL)" in api_run
assert "api_local_cancelled_flag = 0;" in api_run
assert "(read_buttons() & ORBIS_PAD_BUTTON_SQUARE) != 0" in api_run

# The Model Manager's selected verified GGUF must reach the real backend ABI.
ui = (ROOT / "src" / "ui" / "workbench_app.c").read_text(encoding="utf-8")
ui_header = (ROOT / "src" / "ui" / "workbench_app.h").read_text(encoding="utf-8")
for required in (
    '#include "workbench_llama_backend.h"',
    '#include "workbench_agent_protocol.h"',
    "wb_model_backend_initialize_llama(&gguf_backend, path, options)",
    "wb_model_backend_begin(&gguf_backend, &request)",
    "wb_model_backend_poll(&gguf_backend, chunk, sizeof(chunk), &state)",
    "wb_model_verify_catalog_file(model_load_id)",
    "SetRow rows[3]",
    "wb_ui_settings_row_at(mouse_x, mouse_y, 3)",
    "int wb_app_model_ready(void)",
    "int wb_app_model_complete(const char *task, char *out, size_t capacity,",
    "model_load_worker",
    "GGUF model loaded",
):
    assert required in ui, f"GGUF activation path missing: {required}"
assert "wb_app_model_ready" in ui_header and "wb_app_model_complete" in ui_header

# The pinned Garlic final ELF must include the cross-built llama.cpp archives.
build_chat = (ROOT / "vendor" / "garlic-llm" / "build_chat.py").read_text(encoding="utf-8")
for required in (
    "WB_GGUF_LINK_ARGS = []",
    "libworkbench_llama_backend.a",
    "llama.cpp/src/libllama.a",
    "llama.cpp/ggml/src/libggml-base.a",
    '"--end-group", "-lc++"',
):
    assert required in build_chat, f"GGUF final-link integration missing: {required}"
overlay = (ROOT / "scripts" / "apply_garlic_workbench.sh").read_text(encoding="utf-8")
assert "workbench_llama_backend.h" in overlay and "workbench_model_backend.c" in overlay

# Keep the PS4 HTTP downloader aligned with the OpenOrbis header contract.
downloader = (ROOT / "src" / "ai" / "workbench_model_download_ps4.c").read_text(encoding="utf-8")
assert "#include \"curl/curl.h\"" in downloader
assert "CURLOPT_SSL_VERIFYPEER,1L" in downloader
assert "CURLOPT_SSL_VERIFYHOST,2L" in downloader
assert 'CURLOPT_PROTOCOLS_STR,"https"' in downloader
assert 'CURLOPT_REDIR_PROTOCOLS_STR,"https"' in downloader
assert "CURLOPT_CAINFO,WB_CA_BUNDLE_PATH" in downloader
assert "CURLOPT_FOLLOWLOCATION,1L" in downloader
assert "CURLOPT_RANGE,range" in downloader
assert "curl_easy_perform(curl)" in downloader
assert "wb_model_download_last_host(void)" in downloader
assert "wb_model_download_last_error(void)" in downloader
assert "sceHttpSendRequest" not in downloader
assert "sceHttpGetLastErrno" not in downloader
assert "sceHttp" not in downloader
assert "CURLOPT_CAINFO,WB_CA_BUNDLE_PATH" in downloader
assert "CURLOPT_MAXREDIRS,8L" in downloader
assert "curl_easy_strerror" in downloader
assert "state == 2 && result <= -260000000" in ui
assert "wb_model_download_last_host()" in ui
assert "load_state == 3 && state != 2" in ui
assert 'memcmp(magic,"GGUF",4)!=0' in downloader
assert "wb_sha256_final(&c,digest)" in downloader

# Model Manager and file-edit workflow are part of the shipped UI/agent contract.
ui = (ROOT / "src" / "ui" / "workbench_app.c").read_text(encoding="utf-8")
input_h = (ROOT / "src" / "ui" / "workbench_input_ps4.h").read_text(encoding="utf-8")
input_c = (ROOT / "src" / "ui" / "workbench_input_ps4.c").read_text(encoding="utf-8")
for required in (
    '#include "workbench_model_catalog.h"',
    '#include "workbench_model_download_ps4.h"',
    "pthread_create(&model_download_thread",
    "wb_model_download_catalog(model_download_id",
    '"Model manager"',
    '"Model Manager"',
    "WB_INPUT_CTRL_M",
    "model_download_progress",
    "wb_model_download_cancel()",
    "wb_model_download_clear_cancel()",
    "model_download_is_running(void)",
    "pthread_mutex_lock(&model_download_lock)",
    "Press Square to cancel safely",
):
    assert required in ui, f"Model Manager UI missing: {required}"
assert "Download failed (code %d)" in ui
assert "WB_INPUT_CTRL_M" in input_h
assert "case 16: pressed |= WB_INPUT_CTRL_M;" in input_c
assert "(void)sceSysmoduleLoadModule(ORBIS_SYSMODULE_KEYBOARD);" in input_c
assert "(void)sceKeyboardInit();" in input_c
main_patch = (ROOT / "scripts" / "patch_garlic_main.py").read_text(encoding="utf-8")
for required in (
    "wb_app_handle(wb_buttons, keyboard)",
    "ORBIS_PAD_BUTTON_CROSS",
    "ORBIS_PAD_BUTTON_CIRCLE",
    "ORBIS_PAD_BUTTON_UP",
    "ORBIS_PAD_BUTTON_DOWN",
    "ORBIS_PAD_BUTTON_LEFT",
    "ORBIS_PAD_BUTTON_RIGHT",
):
    assert required in main_patch, f"DualShock 4 input bridge missing: {required}"
assert "#include <stdlib.h>" in downloader
assert "#define WB_DOWNLOAD_CHUNK (64u*1024u)" in downloader
assert "curl_easy_init()" in downloader
assert "curl_easy_cleanup(curl)" in downloader
assert "CURLOPT_RANGE,range" in downloader
assert "uint8_t buffer[WB_DOWNLOAD_CHUNK]" not in downloader
assert "read each relevant text file with read_workspace_file" in api_run
assert "propose_update_file or propose_create_file" in api_run
assert "65536 bytes per file" in api_run
print("Garlic bridge, Model Manager, and file-edit workflow contract checks passed")
