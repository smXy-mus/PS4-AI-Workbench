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

generation = function_body(api_run, "static int api_turn(")
assert "api_local_cancelled_flag = 1" in generation
assert "api_chat_step(produced + think_n)" in generation

assert "wb_run_local_agent_task(wb_task)" in main
assert "start_turn(wb_task)" not in main
assert "static void wb_run_local_agent_task(const char *task)" in api_run
assert "wb_agent_session_run(&config, answer, sizeof(answer), &rounds)" in api_run
assert "config.dispatch = (workspace && proposals) ? wb_local_agent_dispatch : NULL;" in api_run

print("Garlic in-process bridge contract checks passed")
