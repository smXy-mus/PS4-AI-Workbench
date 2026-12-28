#ifndef WORKBENCH_AGENT_PROTOCOL_H
#define WORKBENCH_AGENT_PROTOCOL_H

#include <stddef.h>

#define WB_AGENT_MAX_TOOL_CALLS 1
#define WB_AGENT_CONTENT_MAX 4096
#define WB_AGENT_TOOL_ID_MAX 64
#define WB_AGENT_TOOL_NAME_MAX 128
#define WB_AGENT_ARGUMENTS_MAX 65536
#define WB_AGENT_RESPONSE_MAX (1024u * 1024u)

typedef struct {
    char id[WB_AGENT_TOOL_ID_MAX];
    char name[WB_AGENT_TOOL_NAME_MAX];
    char arguments[WB_AGENT_ARGUMENTS_MAX];
} WbAgentToolCall;

typedef struct {
    char content[WB_AGENT_CONTENT_MAX];
    WbAgentToolCall calls[WB_AGENT_MAX_TOOL_CALLS];
    size_t call_count;
    int has_tool_calls;
} WbAgentReply;

/* Parse one non-streaming OpenAI-compatible Garlic chat completion.
 * Accepts string or object-valued function.arguments, but bounds every field.
 * Returns 1 for a structurally valid completion, 0 for malformed/oversized data.
 */
int wb_agent_parse_completion(const char *json, size_t length, WbAgentReply *reply);

/* Build the assistant tool_calls message and matching role=tool result message.
 * Both return 1 on success and 0 if the destination is too small.
 */
int wb_agent_format_assistant_calls(const WbAgentReply *reply, char *out, size_t capacity);
int wb_agent_format_tool_result(const char *tool_call_id, const char *result_json,
                                char *out, size_t capacity);

#endif
