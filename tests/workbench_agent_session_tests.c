#include "workbench_agent_session.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct { int calls; int dispatches; int cancel_after; int always_tool; int transport_fail; int bad_reply; int dispatch_fail; int final_only; } Mock;
static const char *tool_reply =
"{\"choices\":[{\"message\":{\"content\":\"\",\"tool_calls\":[{\"id\":\"call-1\",\"type\":\"function\",\"function\":{\"name\":\"propose_create_file\",\"arguments\":\"{\\\"path\\\":\\\"hello.txt\\\",\\\"content\\\":\\\"hello\\\"}\"}}]}}]}";
static const char *final_reply =
"{\"choices\":[{\"message\":{\"content\":\"Proposal staged. Review it before applying.\",\"tool_calls\":[]}}]}";
static int mock_transport(void *opaque, const char *request, char *response, size_t cap) {
    Mock *m=(Mock*)opaque;
    assert(strstr(request, "\"parallel_tool_calls\":false"));
    assert(strstr(request, "\"stream\":false"));
    assert(strstr(request, "\"tools\":[]"));
    ++m->calls;
    if (m->transport_fail) return 0;
    snprintf(response, cap, "%s", m->bad_reply ? "{bad" :
             (m->final_only ? final_reply : (m->always_tool || m->calls == 1 ? tool_reply : final_reply)));
    return 1;
}
static int mock_dispatch(void *opaque, const WbAgentReply *reply,
                         char *assistant, size_t ac, char *tool, size_t tc) {
    Mock *m=(Mock*)opaque;
    assert(reply->has_tool_calls && reply->call_count == 1);
    if (m->dispatch_fail) return 0;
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

    /* General chat must work without a workspace or dispatcher. */
    memset(&mock,0,sizeof(mock));
    mock.final_only=1;
    c.dispatch=NULL;
    assert(wb_agent_session_run(&c,answer,sizeof(answer),&rounds)==WB_AGENT_SESSION_OK);
    assert(!strcmp(answer,"Proposal staged. Review it before applying."));
    assert(mock.calls==1 && mock.dispatches==0);

    /* A model-only session must fail closed if the model asks for a tool. */
    memset(&mock,0,sizeof(mock));
    c.dispatch=NULL;
    assert(wb_agent_session_run(&c,answer,sizeof(answer),&rounds)==WB_AGENT_SESSION_TOOL_ERROR);
    assert(mock.calls==1 && mock.dispatches==0);

    c.dispatch=mock_dispatch;
    c.tools_json=NULL;
    memset(&mock,0,sizeof(mock));
    mock.final_only=1;
    assert(wb_agent_session_run(&c,answer,sizeof(answer),&rounds)==WB_AGENT_SESSION_OK);
    assert(mock.calls==1 && mock.dispatches==0);
    c.tools_json="[]";

    memset(&mock,0,sizeof(mock));
    mock.cancel_after=1;
    assert(wb_agent_session_run(&c,answer,sizeof(answer),&rounds)==WB_AGENT_SESSION_CANCELLED);

    memset(&mock,0,sizeof(mock));
    mock.transport_fail=1;
    assert(wb_agent_session_run(&c,answer,sizeof(answer),&rounds)==WB_AGENT_SESSION_TRANSPORT_ERROR);

    memset(&mock,0,sizeof(mock));
    mock.bad_reply=1;
    assert(wb_agent_session_run(&c,answer,sizeof(answer),&rounds)==WB_AGENT_SESSION_INVALID_REPLY);

    memset(&mock,0,sizeof(mock));
    mock.dispatch_fail=1;
    assert(wb_agent_session_run(&c,answer,sizeof(answer),&rounds)==WB_AGENT_SESSION_TOOL_ERROR);

    memset(&mock,0,sizeof(mock));
    mock.always_tool=1;
    assert(wb_agent_session_run(&c,answer,sizeof(answer),&rounds)==WB_AGENT_SESSION_LIMIT);
    assert(mock.calls==WB_AGENT_MAX_ROUNDS && mock.dispatches==WB_AGENT_MAX_ROUNDS);
    assert(rounds==WB_AGENT_MAX_ROUNDS);
    puts("agent session tests passed");
    return 0;
}
