#define _XOPEN_SOURCE 700
#include "workbench_app.h"
#include "workspace_c.h"
#include "ui.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define WB_UI_ENTRIES 48
#define WB_UI_TEXT 4096
#define WB_UI_ROOT "/data/workbench"

static WbWorkspace workspace;
static WbEntry entries[WB_UI_ENTRIES];
static size_t entry_count;
static char cwd[WB_PATH_MAX];
static char labels[WB_UI_ENTRIES + 1][112];
static char descs[WB_UI_ENTRIES + 1][96];
static char preview[WB_UI_TEXT];
static char note[640];
static int selected;
static int first_visible;
static int active;
static int in_preview;
static const char *toast;

static int collect_entry(const WbEntry *entry, void *unused) {
    (void)unused;
    if (entry_count >= WB_UI_ENTRIES) return 0;
    entries[entry_count++] = *entry;
    return 1;
}

static const char *base_name(const char *path) {
    const char *slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
}

static void refresh(void) {
    entry_count = 0;
    if (wb_workspace_list(&workspace, cwd, WB_UI_ENTRIES, collect_entry, NULL) < 0) {
        toast = "Cannot read this folder";
        return;
    }
    if (selected >= (int)entry_count) selected = entry_count ? (int)entry_count - 1 : 0;
    if (selected < 0) selected = 0;
    if (first_visible > selected) first_visible = selected;
    if (selected >= first_visible + 6) first_visible = selected - 5;
    toast = NULL;
}

void wb_app_toggle(void) {
    if (active) {
        active = 0;
        in_preview = 0;
        return;
    }
    if (mkdir(WB_UI_ROOT, 0700) != 0 && access(WB_UI_ROOT, F_OK) != 0) {
        toast = "Cannot create /data/workbench";
        return;
    }
    if (!wb_workspace_open(&workspace, WB_UI_ROOT)) {
        toast = "Cannot open workspace folder";
        return;
    }
    cwd[0] = 0;
    selected = 0;
    first_visible = 0;
    in_preview = 0;
    active = 1;
    refresh();
}

int wb_app_active(void) { return active; }

static void open_selected(void) {
    if (selected < 0 || selected >= (int)entry_count) return;
    WbEntry *e = &entries[selected];
    if (e->is_directory) {
        if (snprintf(cwd, sizeof(cwd), "%s", e->path) >= (int)sizeof(cwd)) {
            toast = "Folder path is too long";
            return;
        }
        selected = 0;
        refresh();
        return;
    }
    size_t n = 0;
    if (!wb_workspace_read_text(&workspace, e->path, preview, sizeof(preview), &n)) {
        snprintf(preview, sizeof(preview), "This file is binary, too large, or cannot be read.");
        n = strlen(preview);
    }
    if (n > 520) {
        preview[500] = '\0';
        strcat(preview, "\n\n[Preview truncated]");
    }
    snprintf(note, sizeof(note), "%s\n\n%s", e->path, preview);
    in_preview = 1;
}

static void go_parent(void) {
    if (!cwd[0]) {
        active = 0;
        return;
    }
    char *slash = strrchr(cwd, '/');
    if (slash) *slash = '\0';
    else cwd[0] = '\0';
    selected = 0;
    refresh();
}

static void create_empty(WbKeyboardFn keyboard) {
    char name[128] = {0};
    char full[WB_PATH_MAX];
    if (!keyboard || !keyboard(name, sizeof(name) - 1, 0) || !name[0]) return;
    if (strchr(name, '/') || strchr(name, '\\') || !strcmp(name, ".") || !strcmp(name, "..")) {
        toast = "Use a simple file name";
        return;
    }
    char rel[WB_PATH_MAX];
    int n = cwd[0] ? snprintf(rel, sizeof(rel), "%s/%s", cwd, name)
                   : snprintf(rel, sizeof(rel), "%s", name);
    if (n < 0 || (size_t)n >= sizeof(rel) ||
        !wb_workspace_resolve_new(&workspace, rel, full, sizeof(full))) {
        toast = "Invalid path or file already exists";
        return;
    }
    int fd = open(full, O_WRONLY | O_CREAT | O_EXCL, 0600);
    if (fd < 0) {
        toast = "Could not create file";
        return;
    }
    close(fd);
    toast = "Empty file created";
    refresh();
}

void wb_app_handle(unsigned pressed, WbKeyboardFn keyboard) {
    if (!active) return;
    if (in_preview) {
        if (pressed & 0x00000002u) in_preview = 0;      /* Circle: back to list */
        else if (pressed & 0x00000004u) active = 0;    /* Triangle: close Workbench */
        return;
    }
    if (pressed & 0x00000002u) { go_parent(); return; } /* Circle */
    if (pressed & 0x00000004u) { active = 0; return; }  /* Triangle */
    if (pressed & 0x00000010u) { if (selected > 0) --selected; refresh(); return; } /* Up */
    if (pressed & 0x00000020u) { if (selected + 1 < (int)entry_count) ++selected; refresh(); return; } /* Down */
    if (pressed & 0x00000040u) { create_empty(keyboard); return; } /* Square: quick create */
    if ((pressed & 0x00000001u) && entry_count) open_selected();
}

void wb_app_draw(void) {
    if (!active) return;
    if (in_preview) {
        SetRow rows[1] = {{"Text preview", NULL, NULL, SR_INFO, 0}};
        draw_settings_page("Workbench", "File preview", rows, 1, 0,
                           note, toast, toast ? 1.0f : 0.0f);
        return;
    }
    enum { VISIBLE_ROWS = 6 };
    SetRow rows[VISIBLE_ROWS];
    int shown = 0;
    for (size_t i = (size_t)first_visible; i < entry_count && shown < VISIBLE_ROWS; ++i, ++shown) {
        const char *name = base_name(entries[i].path);
        snprintf(labels[shown], sizeof(labels[shown]), "%s%s", entries[i].is_directory ? "[DIR] " : "", name);
        snprintf(descs[shown], sizeof(descs[shown]), "%s  ·  %llu bytes",
                 entries[i].is_directory ? "Folder" : "File",
                 (unsigned long long)entries[i].size);
        rows[shown].label = labels[shown];
        rows[shown].desc = descs[shown];
        rows[shown].value = NULL;
        rows[shown].kind = entries[i].is_directory ? SR_PAGE : SR_ACTION;
        rows[shown].on = 0;
    }
    char path[WB_PATH_MAX + 32];
    snprintf(path, sizeof(path), "Workbench  /  %s", cwd[0] ? cwd : "root");
    char hint[160];
    if (!entry_count) snprintf(hint, sizeof(hint), "Empty folder  ·  □ Create file  ·  O Back  ·  △ Close");
    else snprintf(hint, sizeof(hint), "%u-%u of %u  ·  X Open  ·  □ New file  ·  O Back  ·  △ Close",
                  (unsigned)(first_visible + 1), (unsigned)(first_visible + (size_t)shown),
                  (unsigned)entry_count);
    draw_settings_page(path, "Workspace", rows, shown, selected - first_visible,
                       hint, toast, toast ? 1.0f : 0.0f);
}
