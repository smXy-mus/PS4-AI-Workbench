#include "workbench_agent_protocol.h"

#include <assert.h>
#include <string.h>
#include <stdio.h>

int main(void) {
    {
        const char *history =
            "[{\"role\":\"system\",\"content\":\"system\"},"
            "{\"role\":\"assistant\",\"content\":null,\"tool_calls\":[{\"id\":\"t1\","
            "\"type\":\"function\",\"function\":{\"name\":\"read_workspace_file\",\"arguments\":\"{}\"}}]},"
            "{\"role\":\"tool\",\"tool_call_id\":\"t1\",\"content\":\"{\\\"ok\\\":true}\"}]";
        WbAgentChatMessage parsed[WB_AGENT_CHAT_MESSAGE_MAX];
        size_t count = 0;
        assert(wb_agent_parse_messages(history, parsed, WB_AGENT_CHAT_MESSAGE_MAX, &count));
        assert(count == 3);
        assert(!strcmp(parsed[1].role, "assistant"));
        assert(strstr(parsed[1].content, "read_workspace_file") != NULL);
        assert(!strcmp(parsed[2].role, "tool"));
        assert(strstr(parsed[2].content, "\"ok\"") != NULL);
        assert(!wb_agent_parse_messages(
            "[{\"role\":\"assistant\",\"content\":null}]",
            parsed, WB_AGENT_CHAT_MESSAGE_MAX, &count));
    }


    {
        const char *tool_history =
            "{\"model\":\"GGUF-local\",\"messages\":[{\"role\":\"system\",\"content\":\"system\"},"
            "{\"role\":\"user\",\"content\":\"edit file\"},"
            "{\"role\":\"assistant\",\"content\":null,\"tool_calls\":[{\"id\":\"gguf_local_1\","
            "\"type\":\"function\",\"function\":{\"name\":\"read_workspace_file\",\"arguments\":\"{}\"}}]},"
            "{\"role\":\"tool\",\"tool_call_id\":\"gguf_local_1\",\"content\":\"{\\\"ok\\\":true}\"}],"
            "\"tools\":[{\"type\":\"function\",\"function\":{\"name\":\"read_workspace_file\"}}],"
            "\"max_tokens\":128}";
        char parsed_messages[8192], parsed_tools[4096];
        unsigned parsed_max_tokens = 0;
        assert(wb_agent_parse_request(tool_history, parsed_messages, sizeof(parsed_messages),
                                      parsed_tools, sizeof(parsed_tools), &parsed_max_tokens));
        assert(parsed_max_tokens == 128);
        assert(strstr(parsed_messages, "\"tool_call_id\"") != NULL);
        assert(strstr(parsed_tools, "read_workspace_file") != NULL);
    }


    {
        const char *request_json =
            "{\"model\":\"GGUF-local\",\"messages\":[{\"role\":\"system\",\"content\":\"system\"},"
            "{\"role\":\"user\",\"content\":\"inspect files\"}],\"tools\":[],\"max_tokens\":256}";
        char parsed_messages[4096], parsed_tools[4096];
        unsigned parsed_max_tokens = 0;
        assert(wb_agent_parse_request(request_json, parsed_messages, sizeof(parsed_messages),
                                      parsed_tools, sizeof(parsed_tools), &parsed_max_tokens));
        assert(parsed_max_tokens == 256);
        assert(strstr(parsed_messages, "\"role\":\"user\"") != NULL);
        assert(!strcmp(parsed_tools, "[]"));
        assert(!wb_agent_parse_request("{\"messages\":[],\"tools\":{},\"max_tokens\":0}",
                                       parsed_messages, sizeof(parsed_messages),
                                       parsed_tools, sizeof(parsed_tools), &parsed_max_tokens));
    }


    {
        const char *answer_json = "{\"answer\":\"GGUF local reply\"}";
        const char *call_json = "{\"tool_call\":{\"name\":\"read_workspace_file\",\"arguments\":{\"path\":\"notes.txt\",\"max_bytes\":2048}}}";
        WbAgentReply local;
        char wrapped[8192];
        assert(wb_agent_parse_local_reply(answer_json, strlen(answer_json), &local));
        assert(!local.has_tool_calls && !strcmp(local.content, "GGUF local reply"));
        assert(wb_agent_wrap_local_reply(answer_json, strlen(answer_json), wrapped, sizeof(wrapped)));
        assert(wb_agent_parse_completion(wrapped, strlen(wrapped), &local));
        assert(!local.has_tool_calls && !strcmp(local.content, "GGUF local reply"));
        assert(wb_agent_parse_local_reply(call_json, strlen(call_json), &local));
        assert(local.has_tool_calls && local.call_count == 1);
        {
            char first_id[WB_AGENT_TOOL_ID_MAX];
            snprintf(first_id, sizeof(first_id), "%s", local.calls[0].id);
            assert(wb_agent_parse_local_reply(call_json, strlen(call_json), &local));
            assert(strcmp(first_id, local.calls[0].id) != 0);
        }
        assert(!strcmp(local.calls[0].name, "read_workspace_file"));
        assert(!strcmp(local.calls[0].arguments, "{\"path\":\"notes.txt\",\"max_bytes\":2048}"));
        assert(wb_agent_wrap_local_reply(call_json, strlen(call_json), wrapped, sizeof(wrapped)));
        assert(wb_agent_parse_completion(wrapped, strlen(wrapped), &local));
        assert(local.has_tool_calls && !strcmp(local.calls[0].name, "read_workspace_file"));
        assert(!wb_agent_parse_local_reply("{\"answer\":\"x\",\"tool_call\":{}}", strlen("{\"answer\":\"x\",\"tool_call\":{}}"), &local));
        assert(!wb_agent_parse_local_reply("{\"answer\":\"\"}", strlen("{\"answer\":\"\"}"), &local));
        assert(!wb_agent_parse_local_reply("{\"tool_call\":{\"name\":\"x\",\"arguments\":[]}}", strlen("{\"tool_call\":{\"name\":\"x\",\"arguments\":[]}}"), &local));
    }


    const char *response =
        "{\"choices\":[{\"message\":{\"content\":null,\"tool_calls\":[{\"id\":\"call_abc_1\","
        "\"type\":\"function\",\"function\":{\"name\":\"read_workspace_file\","
        "\"arguments\":\"{\\\"path\\\":\\\"docs/hello.md\\\",\\\"max_bytes\\\":1024}\"}}]},"
        "\"finish_reason\":\"tool_calls\"}]}";
    WbAgentReply reply;
    char assistant[140000], result[140000];
    char messages[12000], next_messages[16000], request[24000], extracted_tools[4096];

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


    assert(wb_agent_extract_tools("{\"tools\":[{\"type\":\"function\",\"function\":{\"name\":\"read_workspace_file\"}}]}",
                                  extracted_tools, sizeof(extracted_tools)));
    assert(strstr(extracted_tools, "\"read_workspace_file\"") != NULL);
    assert(!wb_agent_extract_tools("{\"functions\":[]}", extracted_tools, sizeof(extracted_tools)));

    assert(wb_agent_format_initial_messages("You are a careful file agent.", "Create a notes file.",
                                             messages, sizeof(messages)));
    assert(strstr(messages, "\"role\":\"system\"") != NULL);
    assert(wb_agent_append_message(messages, assistant, next_messages, sizeof(next_messages)));
    assert(wb_agent_append_message(next_messages, result, messages, sizeof(messages)));
    assert(wb_agent_build_request("Ternary Bonsai 2.5 27B", messages,
             "[{\"type\":\"function\",\"function\":{\"name\":\"read_workspace_file\"}}]",
             1024, request, sizeof(request)));
    assert(strstr(request, "\"parallel_tool_calls\":false") != NULL);
    assert(strstr(request, "\"stream\":false") != NULL);
    assert(strstr(request, "\"max_tokens\":1024") != NULL);
    assert(!wb_agent_build_request("model", "{}", "[]", 1024, request, sizeof(request)));
    assert(!wb_agent_build_request("model", "[]", "{}", 0, request, sizeof(request)));

    /* Strict JSON validation: reject malformed primitive tokens and numbers. */
    assert(!wb_agent_build_request("model", "[{\"role\":\"user\",\"content\":tru}]", "[]",
                                   64, request, sizeof(request)));
    assert(!wb_agent_build_request("model", "[]", "[{\"x\":01}]", 64,
                                   request, sizeof(request)));
    assert(!wb_agent_build_request("model", "[]", "[{\"x\":1.}]", 64,
                                   request, sizeof(request)));
    assert(!wb_agent_build_request("model", "[]", "[{\"x\":2e+}]", 64,
                                   request, sizeof(request)));
    assert(wb_agent_build_request("model", "[]",
             "[{\"x\":true,\"y\":null,\"z\":-1.25e+3}]", 64,
             request, sizeof(request)));


    {
        const char *parallel =
            "{\"choices\":[{\"message\":{\"content\":null,\"tool_calls\":["
            "{\"id\":\"a\",\"function\":{\"name\":\"read_workspace_file\",\"arguments\":\"{}\"}},"
            "{\"id\":\"b\",\"function\":{\"name\":\"read_workspace_file\",\"arguments\":\"{}\"}}]}}]}";
        const char *empty_calls =
            "{\"choices\":[{\"message\":{\"content\":\"No tool needed.\",\"tool_calls\":[]}}]}";
        assert(!wb_agent_parse_completion(parallel, strlen(parallel), &reply));
        assert(wb_agent_parse_completion(empty_calls, strlen(empty_calls), &reply));
        assert(!reply.has_tool_calls && !strcmp(reply.content, "No tool needed."));
    }
    assert(wb_agent_append_message("[ \\n ]", "{\"role\":\"user\",\"content\":\"next\"}",
                                   next_messages, sizeof(next_messages)));
    assert(!strcmp(next_messages, "[{\"role\":\"user\",\"content\":\"next\"}]"));

    {
        const char *empty_id =
            "{\"choices\":[{\"message\":{\"content\":null,\"tool_calls\":["
            "{\"id\":\"\",\"function\":{\"name\":\"read_workspace_file\",\"arguments\":\"{}\"}}]}}]}";
        assert(!wb_agent_parse_completion(empty_id, strlen(empty_id), &reply));
    }

    assert(!wb_agent_parse_completion("{broken", 7, &reply));
    assert(!wb_agent_parse_completion(response, WB_AGENT_RESPONSE_MAX + 1u, &reply));

    {
        const char *chat =
            "[{\"role\":\"system\",\"content\":\"You are local.\"},"
            "{\"role\":\"user\",\"content\":\"Hello\\nworld\"}]";
        WbAgentChatMessage parsed[WB_AGENT_CHAT_MESSAGE_MAX];
        size_t parsed_count = 0;
        assert(wb_agent_parse_messages(chat, parsed, WB_AGENT_CHAT_MESSAGE_MAX, &parsed_count));
        assert(parsed_count == 2);
        assert(!strcmp(parsed[0].role, "system"));
        assert(!strcmp(parsed[1].role, "user"));
        assert(!strcmp(parsed[1].content, "Hello\\nworld"));
        assert(!wb_agent_parse_messages("[{\"role\":\"developer\",\"content\":\"x\"}]",
                                        parsed, WB_AGENT_CHAT_MESSAGE_MAX, &parsed_count));
        assert(!wb_agent_parse_messages("[{\"role\":\"user\",\"content\":null}]",
                                        parsed, WB_AGENT_CHAT_MESSAGE_MAX, &parsed_count));
    }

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
