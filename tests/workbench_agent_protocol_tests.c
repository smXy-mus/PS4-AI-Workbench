#include "workbench_agent_protocol.h"

#include <assert.h>
#include <string.h>

int main(void) {
    const char *response =
        "{\"choices\":[{\"message\":{\"content\":null,\"tool_calls\":[{\"id\":\"call_abc_1\","
        "\"type\":\"function\",\"function\":{\"name\":\"read_workspace_file\","
        "\"arguments\":\"{\\\"path\\\":\\\"docs/hello.md\\\",\\\"max_bytes\\\":1024}\"}}]},"
        "\"finish_reason\":\"tool_calls\"}]}";
    WbAgentReply reply;
    char assistant[140000], result[140000];

    assert(wb_agent_parse_completion(response, strlen(response), &reply));
    assert(reply.has_tool_calls && reply.call_count == 1);
    assert(!strcmp(reply.calls[0].id, "call_abc_1"));
    assert(!strcmp(reply.calls[0].name, "read_workspace_file"));
    assert(!strcmp(reply.calls[0].arguments, "{\"path\":\"docs/hello.md\",\"max_bytes\":1024}"));
    assert(wb_agent_format_assistant_calls(&reply, assistant, sizeof(assistant)));
    assert(strstr(assistant, "\"role\":\"assistant\"") != NULL);
    assert(strstr(assistant, "\"tool_calls\"") != NULL);
    assert(strstr(assistant, "read_workspace_file") != NULL);

    assert(wb_agent_format_tool_result("call_abc_1", "{\"ok\":true,\"result\":\"line\\nnext\"}",
                                       result, sizeof(result)));
    assert(strstr(result, "\"role\":\"tool\"") != NULL);
    assert(strstr(result, "\"tool_call_id\":\"call_abc_1\"") != NULL);
    assert(strstr(result, "\\nnext") != NULL);

    assert(!wb_agent_parse_completion("{\"choices\":[]}", 14, &reply));
    assert(!wb_agent_parse_completion("{broken", 7, &reply));
    assert(!wb_agent_parse_completion(response, WB_AGENT_RESPONSE_MAX + 1u, &reply));

    {
        const char *object_args =
            "{\"choices\":[{\"message\":{\"content\":\"Working\","
            "\"tool_calls\":[{\"id\":\"c2\",\"function\":{\"name\":\"list_workspace_files\","
            "\"arguments\":{\"directory\":\"\",\"recursive\":true}}}]}}]}";
        assert(wb_agent_parse_completion(object_args, strlen(object_args), &reply));
        assert(!strcmp(reply.content, "Working"));
        assert(!strcmp(reply.calls[0].arguments, "{\"directory\":\"\",\"recursive\":true}"));
    }
    return 0;
}
