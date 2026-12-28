#ifndef WORKBENCH_APP_H
#define WORKBENCH_APP_H

typedef int (*WbKeyboardFn)(char *out, int max, int edit);

void wb_app_toggle(void);
int wb_app_active(void);
void wb_app_handle(unsigned pressed, WbKeyboardFn keyboard);
void wb_app_draw(void);

#include "proposals.h"
#include "workspace_c.h"
WbProposalStore* wb_app_proposals(void);
/* Main-thread-owned workspace; callers must not retain it across app teardown. */
WbWorkspace* wb_app_workspace(void);

#endif
