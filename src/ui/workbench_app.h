#ifndef WORKBENCH_APP_H
#define WORKBENCH_APP_H

typedef int (*WbKeyboardFn)(char *out, int max, int edit);

void wb_app_toggle(void);
int wb_app_active(void);
void wb_app_handle(unsigned pressed, WbKeyboardFn keyboard);
void wb_app_draw(void);

#endif
