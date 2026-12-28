#include "workbench_agent_session.h"

#include <stdlib.h>
#include <string.h>

static int is_cancelled(const WbAgentSessionConfig *c) {
    return c->cancelled && c->cancelled(c->context);
}

WbAgentSessionResult wb_agent_session_run(const WbAgentSessionConfig *c,
                                           char *final_answer,
                                           size_t final_capacity,
                                           unsigned *rounds_used) {
    char *messages = NULL, *next_messages = NULL, *request = NULL, *response = NULL;
    char *assistant = NULL, *tool = NULL;
    const char *tools_json;
    WbAgentSessionResult result = WB_AGENT_SESSION_BUFFER_ERROR;
    unsigned round = 0;

    if (rounds_used) *rounds_used = 0;
    if (final_answer && final_capacity) final_answer[0] = '\0';
    if (!c || !c->transport || !c->model ||
        !c->system_prompt || !c->user_task || !final_answer || !final_capacity ||
        c->max_tokens < 1 || c->max_tokens > 8192)
        return WB_AGENT_SESSION_INVALID_REPLY;

    /* A null catalog means a true model-only session: no workspace and no tools. */
    tools_json = c->tools_json ? c->tools_json : "[]";

    messages = (char *)malloc(WB_AGENT_SESSION_JSON_MAX);
    next_messages = (char *)malloc(WB_AGENT_SESSION_JSON_MAX);
    request = (char *)malloc(WB_AGENT_SESSION_JSON_MAX);
    response = (char *)malloc(WB_AGENT_SESSION_JSON_MAX);
    /* JSON string escaping can expand arbitrary UTF-8/control-heavy arguments
     * and tool results. Give both serialized messages the full protocol cap. */
    assistant = (char *)malloc(WB_AGENT_SESSION_JSON_MAX);
    tool = (char *)malloc(WB_AGENT_SESSION_JSON_MAX);
    if (!messages || !next_messages || !request || !response || !assistant || !tool)
        goto cleanup;

    if (!wb_agent_format_initial_messages(c->system_prompt, c->user_task,
                                            messages, WB_AGENT_SESSION_JSON_MAX)) {
        result = WB_AGENT_SESSION_BUFFER_ERROR;
        goto cleanup;
    }

    for (round = 0; round < WB_AGENT_MAX_ROUNDS; ++round) {
        WbAgentReply reply;
        size_t response_len;
        if (is_cancelled(c)) { result = WB_AGENT_SESSION_CANCELLED; goto cleanup; }
        response[0] = '\0';
        if (!wb_agent_build_request(c->model, messages, tools_json, c->max_tokens,
                                    request, WB_AGENT_SESSION_JSON_MAX)) {
            result = WB_AGENT_SESSION_BUFFER_ERROR;
            goto cleanup;
        }
        if (!c->transport(c->context, request, response, WB_AGENT_SESSION_JSON_MAX)) {
            result = is_cancelled(c) ? WB_AGENT_SESSION_CANCELLED : WB_AGENT_SESSION_TRANSPORT_ERROR;
            goto cleanup;
        }
        if (is_cancelled(c)) { result = WB_AGENT_SESSION_CANCELLED; goto cleanup; }
        response_len = strnlen(response, WB_AGENT_SESSION_JSON_MAX);
        if (response_len == WB_AGENT_SESSION_JSON_MAX ||
            !wb_agent_parse_completion(response, response_len, &reply)) {
            result = WB_AGENT_SESSION_INVALID_REPLY;
            goto cleanup;
        }
        if (!reply.has_tool_calls) {
            size_t n = strlen(reply.content);
            if (n >= final_capacity) { result = WB_AGENT_SESSION_BUFFER_ERROR; goto cleanup; }
            memcpy(final_answer, reply.content, n + 1);
            result = WB_AGENT_SESSION_OK;
            ++round;
            goto cleanup;
        }
        if (!c->dispatch) {
            result = WB_AGENT_SESSION_TOOL_ERROR;
            goto cleanup;
        }
        assistant[0] = '\0';
        tool[0] = '\0';
        if (!c->dispatch(c->context, &reply, assistant,
                         WB_AGENT_SESSION_JSON_MAX,
                         tool, WB_AGENT_SESSION_JSON_MAX)) {
            result = WB_AGENT_SESSION_TOOL_ERROR;
            goto cleanup;
        }
        if (!wb_agent_append_message(messages, assistant, next_messages,
                                     WB_AGENT_SESSION_JSON_MAX)) {
            result = WB_AGENT_SESSION_BUFFER_ERROR;
            goto cleanup;
        }
        {
            char *swap = messages;
            messages = next_messages;
            next_messages = swap;
        }
        if (!wb_agent_append_message(messages, tool, next_messages,
                                     WB_AGENT_SESSION_JSON_MAX)) {
            result = WB_AGENT_SESSION_BUFFER_ERROR;
            goto cleanup;
        }
        {
            char *swap = messages;
            messages = next_messages;
            next_messages = swap;
        }
        if (rounds_used) *rounds_used = round + 1;
    }
    result = WB_AGENT_SESSION_LIMIT;

cleanup:
    if (rounds_used && result == WB_AGENT_SESSION_OK && *rounds_used == 0)
        *rounds_used = round;
    free(messages);
    free(next_messages);
    free(request);
    free(response);
    free(assistant);
    free(tool);
    return result;
}
