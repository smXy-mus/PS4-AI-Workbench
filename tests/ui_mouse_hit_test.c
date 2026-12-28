#include <assert.h>

#define SCREEN_W 1920
#define HEADER_H 100
typedef struct { int line; } TestFont;
static TestFont font_big = {48};

#include "../src/ui/workbench_ui_mouse.inc"

int main(void) {
    const int x = 960;
    const int first_y = HEADER_H + 46 + font_big.line + 26;
    assert(wb_ui_settings_row_at(x, first_y, 2) == 0);
    assert(wb_ui_settings_row_at(x, first_y + 99, 2) == 0);
    assert(wb_ui_settings_row_at(x, first_y + 100, 2) == -1);
    assert(wb_ui_settings_row_at(x, first_y + 112, 2) == 1);
    assert(wb_ui_settings_row_at(339, first_y, 2) == -1);
    assert(wb_ui_settings_row_at(1580, first_y, 2) == -1);
    assert(wb_ui_settings_row_at(x, first_y, 0) == -1);
    return 0;
}
