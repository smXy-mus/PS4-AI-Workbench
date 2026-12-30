#ifndef WORKBENCH_AGENT_PROTOCOL_H
#define WORKBENCH_AGENT_PROTOCOL_H

#include <stddef.h>
#include "workspace_c.h"
#include "proposals.h"

#define WB_AGENT_MAX_TOOL_CALLS 1
#define WB_AGENT_CONTENT_MAX 16384
#define WB_AGENT_TOOL_ID_MAX 64
#define WB_AGENT_TOOL_NAME_MAX 128
#define WB_AGENT_ARGUMENTS_MAX 65536
#define WB_AGENT_RESPONSE_MAX (1024u * 1024u)
#define WB_AGENT_TOOL_RESULT_MAX 131072u
#define WB_AGENT_CHAT_MESSAGE_MAX 24u

typedef struct {
    char id[WB_AGENT_TOOL_ID_MAX];
    char name[WB_AGENT_TOOL_NAME_MAX];
    char arguments[WB_AGENT_ARGUMENTS_MAX];
} WbAgentToolCall;

typedef struct {
    char role[16];
    char content[WB_AGENT_CONTENT_MAX];
} WbAgentChatMessage;

typedef struct {
    char content[WB_AGENT_CONTENT_MAX];
    WbAgentToolCall calls[WB_AGENT_MAX_TOOL_CALLS];
    size_t call_count;
    int has_tool_calls;
} WbAgentReply;

#ifdef __cplusplus
extern "C" {
#endif

/* Parse one non-streaming OpenAI-compatible Garlic chat completion.
 * Accepts string or object-valued function.arguments, but bounds every field.
 * Returns 1 for a structurally valid completion, 0 for malformed/oversized data.
 */
int wb_agent_parse_completion(const char *json, size_t length, WbAgentReply *reply);
/* Parse the strict JSON envelope emitted by the local GGUF adapter. A reply is
 * either {"answer":"..."} or {"tool_call":{"name":"...","arguments":{...}}}.
 * The parser converts it into the same bounded agent reply used by Garlic. */
int wb_agent_parse_local_reply(const char *json, size_t length, WbAgentReply *reply);
int wb_agent_wrap_local_reply(const char *json, size_t length,
                              char *completion_json, size_t capacity);
/* Parse a bounded OpenAI-style messages array for the local GGUF backend.
 * Supports null assistant content on tool-call messages and string content elsewhere. */
/* Extract and validate the messages/tools/max_tokens fields from a bounded
 * OpenAI-style request. JSON arrays are copied verbatim into caller buffers. */
int wb_agent_parse_request(const char *request_json,
                           char *messages_json, size_t messages_capacity,
                           char *tools_json, size_t tools_capacity,
                           unsigned *max_tokens);

int wb_agent_parse_messages(const char *json, WbAgentChatMessage *messages,
                            size_t capacity, size_t *message_count);

/* Build the assistant tool_calls message and matching role=tool result message.
 * Both return 1 on success and 0 if the destination is too small.
 */
int wb_agent_format_assistant_calls(const WbAgentReply *reply, char *out, size_t capacity);
int wb_agent_format_tool_result(const char *tool_call_id, const char *result_json,
                                char *out, size_t capacity);

/* Main-thread-only bridge: dispatch one parsed call and format the two messages
 * that must be appended to the next Garlic API request. No file is applied here.
 */
int wb_agent_extract_tools(const char *catalog_json, char *out, size_t capacity);
int wb_agent_format_initial_messages(const char *system_prompt, const char *user_task,
                                      char *out, size_t capacity);
int wb_agent_append_message(const char *messages_json, const char *message_json,
                            char *out, size_t capacity);
int wb_agent_build_request(const char *model, const char *messages_json,
                           const char *tools_json, int max_tokens,
                           char *out, size_t capacity);

int wb_agent_execute_reply(const WbWorkspace *workspace, WbProposalStore *proposals,
                           const WbAgentReply *reply,
                           char *assistant_message, size_t assistant_capacity,
                           char *tool_message, size_t tool_capacity);

#ifdef __cplusplus
}
#endif

#endif
