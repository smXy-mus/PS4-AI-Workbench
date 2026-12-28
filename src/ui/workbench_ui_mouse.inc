/* Included after ui_settings.inc inside Garlic ui.c so the hit-test uses the
 * exact same constants and font metrics as draw_settings_page(). */
int wb_ui_settings_row_at(int px, int py, int n) {
    const int w = 1240;
    const int x = (SCREEN_W - w) / 2;
    int y = HEADER_H + 46 + font_big.line + 26;
    if (px < x || px >= x + w || n <= 0) return -1;
    for (int i = 0; i < n; ++i) {
        const int h = 112; /* Workbench explorer rows all include descriptions. */
        if (py >= y && py < y + h - 12) return i;
        y += h;
    }
    return -1;
}
