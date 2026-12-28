#ifndef WORKBENCH_TOOLS_H
#define WORKBENCH_TOOLS_H

#include "workspace_c.h"
#include "proposals.h"

#include <stddef.h>

/* Execute one allowlisted Garlic tool call. Arguments and results are JSON.
 * Read operations are bounded; writes only stage proposals and never touch files.
 * Returns 1 when a JSON result was produced, otherwise 0 (including output overflow).
 */
int wb_tools_dispatch(const WbWorkspace *workspace, WbProposalStore *proposals,
                      const char *tool_name, const char *arguments_json,
                      char *output, size_t output_capacity);

#endif
