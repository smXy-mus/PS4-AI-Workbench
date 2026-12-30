#ifndef WORKBENCH_APP_H
#define WORKBENCH_APP_H

#include <stddef.h>

typedef int (*WbKeyboardFn)(char *out, int max, int edit);

void wb_app_toggle(void);
int wb_app_active(void);
void wb_app_set_agent_result(const char *result, int ok, unsigned rounds);
void wb_app_handle(unsigned pressed, WbKeyboardFn keyboard);
void wb_app_draw(void);
/* Returns and clears a queued natural-language task for Garlic's resident model. */
int wb_app_take_task(char *out, size_t capacity);
/* GGUF backend controls: activation runs off-thread; completion is local CPU inference. */
int wb_app_model_ready(void);
int wb_app_model_complete(const char *task, char *out, size_t capacity,
                          int (*cancelled)(void *), void *cancel_context);

#include "proposals.h"
#include "workspace_c.h"
WbProposalStore* wb_app_proposals(void);
/* Main-thread-owned workspace; callers must not retain it across app teardown. */
WbWorkspace* wb_app_workspace(void);

#endif
