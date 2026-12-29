#ifndef WORKBENCH_AGENT_SESSION_H
#define WORKBENCH_AGENT_SESSION_H

#include <stddef.h>
#include "workbench_agent_protocol.h"

#define WB_AGENT_MAX_ROUNDS 8
#define WB_AGENT_SESSION_JSON_MAX (1024u * 1024u)

typedef enum {
    WB_AGENT_SESSION_OK = 0,
    WB_AGENT_SESSION_CANCELLED,
    WB_AGENT_SESSION_TRANSPORT_ERROR,
    WB_AGENT_SESSION_INVALID_REPLY,
    WB_AGENT_SESSION_TOOL_ERROR,
    WB_AGENT_SESSION_LIMIT,
    WB_AGENT_SESSION_BUFFER_ERROR
} WbAgentSessionResult;

/* transport performs one bounded, non-streaming inference request and returns
 * a NUL-terminated JSON completion. For a local Garlic adapter it MUST execute
 * synchronously on Garlic's model-owning thread and call the in-process engine
 * directly; it must not use HTTP, sockets, loopback, or a second model runtime.
 * A remote/test adapter may use its own transport, but must bound timeouts and
 * provide cancellation. The session itself never creates worker threads. */
typedef int (*WbAgentTransportFn)(void *context, const char *request,
                                 char *response, size_t response_capacity);

/* Optional when tools are disabled. If the model requests a tool, dispatch is
 * called through a main-thread handoff and returns the matching assistant/tool
 * messages. It must not apply proposals or write workspace files. */
typedef int (*WbAgentDispatchFn)(void *context, const WbAgentReply *reply,
                                 char *assistant_message, size_t assistant_capacity,
                                 char *tool_message, size_t tool_capacity);

typedef int (*WbAgentCancelledFn)(void *context);

typedef struct {
    WbAgentTransportFn transport;
    WbAgentDispatchFn dispatch;
    WbAgentCancelledFn cancelled;
    void *context;
    const char *model;
    const char *tools_json;
    const char *system_prompt;
    const char *user_task;
    int max_tokens;
} WbAgentSessionConfig;

/* Runs a bounded tool loop. final_answer receives the final assistant text.
 * All large buffers are heap allocated; no proposal is auto-applied. */
WbAgentSessionResult wb_agent_session_run(const WbAgentSessionConfig *config,
                                           char *final_answer,
                                           size_t final_capacity,
                                           unsigned *rounds_used);

#endif
