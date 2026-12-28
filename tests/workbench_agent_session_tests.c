#include "workbench_agent_session.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct { int calls; int dispatches; int cancel_after; } Mock;
static const char *tool_reply =
"{\"choices\":[{\"message\":{\"content\":\"\",\"tool_calls\":[{\"id\":\"call-1\",\"type\":\"function\",\"function\":{\"name\":\"propose_create_file\",\"arguments\":\"{\\\"path\\\":\\\"hello.txt\\\",\\\"content\\\":\\\"hello\\\"}\"}}]}}]}";
static const char *final_reply =
"{\"choices\":[{\"message\":{\"content\":\"Proposal staged. Review it before applying.\",\"tool_calls\":[]}}]}";
static int mock_transport(void *opaque, const char *request, char *response, size_t cap) {
    Mock *m=(Mock*)opaque;
    assert(strstr(request, "\"parallel_tool_calls\":false"));
    assert(strstr(request, "\"stream\":false"));
    snprintf(response, cap, "%s", m->calls++ == 0 ? tool_reply : final_reply);
    return 1;
}
static int mock_dispatch(void *opaque, const WbAgentReply *reply,
                         char *assistant, size_t ac, char *tool, size_t tc) {
    Mock *m=(Mock*)opaque;
    assert(reply->has_tool_calls && reply->call_count == 1);
    ++m->dispatches;
    snprintf(assistant, ac, "{\"role\":\"assistant\",\"tool_calls\":[{\"id\":\"call-1\",\"type\":\"function\",\"function\":{\"name\":\"propose_create_file\",\"arguments\":\"{}\"}}]}");
    snprintf(tool, tc, "{\"role\":\"tool\",\"tool_call_id\":\"call-1\",\"content\":\"staged\"}");
    return 1;
}
static int mock_cancel(void *opaque) {
    Mock *m=(Mock*)opaque;
    return m->cancel_after && m->calls >= m->cancel_after;
}
int main(void) {
    Mock mock={0};
    WbAgentSessionConfig c={mock_transport,mock_dispatch,mock_cancel,&mock,
        "Garlic-27B","[]","You edit workspace files safely.","Create hello.txt",128};
    char answer[256];
    unsigned rounds=0;
    assert(wb_agent_session_run(&c,answer,sizeof(answer),&rounds)==WB_AGENT_SESSION_OK);
    assert(!strcmp(answer,"Proposal staged. Review it before applying."));
    assert(mock.calls==2 && mock.dispatches==1 && rounds==1);

    memset(&mock,0,sizeof(mock));
    mock.cancel_after=1;
    assert(wb_agent_session_run(&c,answer,sizeof(answer),&rounds)==WB_AGENT_SESSION_CANCELLED);
    puts("agent session tests passed");
    return 0;
}
