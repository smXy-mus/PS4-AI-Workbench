#define _XOPEN_SOURCE 700
#include "workbench_agent_protocol.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

int main(void) {
    char root[] = "/tmp/wb-agent-XXXXXX";
    char response[2048], assistant[4096], tool[4096], path[512];
    WbWorkspace workspace;
    WbProposalStore proposals;
    WbAgentReply reply;
    const WbProposal *proposal;
    const char *template =
        "{\"choices\":[{\"message\":{\"content\":null,\"tool_calls\":[{\"id\":\"call_stage_1\","
        "\"type\":\"function\",\"function\":{\"name\":\"propose_create_file\","
        "\"arguments\":\"{\\\"path\\\":\\\"notes/result.txt\\\",\\\"content\\\":\\\"hello\\\\nworld\\\",\\\"reason\\\":\\\"agent test\\\"}\"}}]},"
        "\"finish_reason\":\"tool_calls\"}]}";

    assert(mkdtemp(root) != NULL);
    assert(wb_workspace_open(&workspace, root));
    wb_proposals_init(&proposals);
    snprintf(response, sizeof(response), "%s", template);

    assert(wb_agent_parse_completion(response, strlen(response), &reply));
    assert(wb_agent_execute_reply(&workspace, &proposals, &reply,
                                  assistant, sizeof(assistant), tool, sizeof(tool)));
    assert(strstr(assistant, "\"tool_calls\"") != NULL);
    assert(strstr(tool, "\"tool_call_id\":\"call_stage_1\"") != NULL);
    assert(strstr(tool, "awaiting_review") != NULL);
    proposal = wb_proposals_get(&proposals, 1);
    assert(proposal != NULL && proposal->kind == WB_PROPOSAL_CREATE);
    assert(snprintf(path, sizeof(path), "%s/notes", root) > 0);
    assert(access(path, F_OK) != 0); /* Tool execution stages; it never creates destination folders/files. */

    wb_proposals_dispose(&proposals);
    rmdir(root);
    return 0;
}
