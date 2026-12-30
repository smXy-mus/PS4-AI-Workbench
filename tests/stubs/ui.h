#ifndef WORKBENCH_TEST_UI_H
#define WORKBENCH_TEST_UI_H

#include <stdint.h>
#include <stddef.h>
#define SCREEN_W 1920
#define SCREEN_H 1080
extern uint32_t *back;
uint8_t *read_all(const char *path, size_t *size);

typedef enum { SR_PAGE, SR_CHOICE, SR_SWITCH, SR_ACTION, SR_INFO } WorkbenchRowKind;
typedef struct {
    const char *label;
    const char *desc;
    const char *value;
    int kind;
    int on;
} SetRow;

void draw_settings_page(const char *path, const char *title, const SetRow *rows,
                        int n, int focus, const char *note,
                        const char *toast, float toast_alpha);

#endif
