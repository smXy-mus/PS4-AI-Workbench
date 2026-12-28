#define _XOPEN_SOURCE 700
/* The tests intentionally use assert() for checks with side effects. Keep them
 * active in Release builds, where CMake normally defines NDEBUG. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "workspace/workspace_c.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int seen;
static int count_entry(const WbEntry* entry, void* user) {
    (void)user;
    assert(entry->path[0] != '/');
    ++seen;
    return 1;
}

static void put(const char* path, const char* data, size_t n) {
    FILE* f = fopen(path, "wb");
    assert(f);
    assert(fwrite(data, 1, n, f) == n);
    fclose(f);
}

int main(void) {
    char temp[] = "/tmp/wbfs-test-XXXXXX";
    char outside[] = "/tmp/wbfs-outside-XXXXXX";
    char file[1024], sub[1024], binary[1024], link[1024], escaped[1024];
    char buffer[256], backup_buffer[256], backup_rel[256], backup_path[1024];
    size_t length = 0, backup_length = 0;
    WbWorkspace ws;

    assert(mkdtemp(temp));
    assert(mkdtemp(outside));
    snprintf(file, sizeof(file), "%s/readme.txt", temp);
    snprintf(sub, sizeof(sub), "%s/src", temp);
    snprintf(binary, sizeof(binary), "%s/binary.dat", temp);
    snprintf(link, sizeof(link), "%s/escape.txt", temp);
    snprintf(escaped, sizeof(escaped), "%s/outside.txt", outside);

    assert(mkdir(sub, 0700) == 0);
    put(file, "alpha\nbeta\n", 11);
    put(binary, "a\0b", 3);
    put(escaped, "outside", 7);
    assert(symlink(escaped, link) == 0);

    assert(wb_workspace_open(&ws, temp));
    assert(wb_workspace_read_text(&ws, "readme.txt", buffer, sizeof(buffer), &length));
    assert(length == 11 && !strcmp(buffer, "alpha\nbeta\n"));
    assert(!wb_workspace_read_text(&ws, "binary.dat", buffer, sizeof(buffer), &length));
    assert(!wb_workspace_read_text(&ws, "../outside.txt", buffer, sizeof(buffer), &length));
    assert(!wb_workspace_read_text(&ws, "escape.txt", buffer, sizeof(buffer), &length));
    assert(wb_workspace_contains_existing(&ws, "src"));
    assert(!wb_workspace_contains_existing(&ws, "../outside.txt"));

    assert(wb_workspace_resolve_new(&ws, "src/new.txt", buffer, sizeof(buffer)));
    assert(!wb_workspace_resolve_new(&ws, "../new.txt", buffer, sizeof(buffer)));
    assert(!wb_workspace_resolve_new(&ws, "readme.txt", buffer, sizeof(buffer)));

    assert(wb_workspace_replace_text(&ws, "readme.txt", "alpha\\nbeta\\n", 11,
                                     "changed\\n", 8, backup_rel, sizeof(backup_rel)));
    assert(!strcmp(backup_rel, ".wb-backups/wb-XXXXXX") == 0);
    assert(wb_workspace_read_text(&ws, "readme.txt", buffer, sizeof(buffer), &length));
    assert(length == 8 && !strcmp(buffer, "changed\\n"));
    assert(wb_workspace_read_text(&ws, backup_rel, backup_buffer, sizeof(backup_buffer), &backup_length));
    assert(backup_length == 11 && !strcmp(backup_buffer, "alpha\\nbeta\\n"));
    assert(!wb_workspace_replace_text(&ws, "readme.txt", "alpha\\nbeta\\n", 11,
                                      "lost update\\n", 12, backup_rel, sizeof(backup_rel)));

    seen = 0;
    assert(wb_workspace_list(&ws, "", 50, count_entry, NULL) >= 3);
    assert(seen >= 3);

    unlink(link);
    unlink(file);
    snprintf(backup_path, sizeof(backup_path), "%s/%s", temp, backup_rel);
    unlink(backup_path);
    snprintf(backup_path, sizeof(backup_path), "%s/.wb-backups", temp);
    rmdir(backup_path);
    unlink(binary);
    unlink(escaped);
    rmdir(sub);
    rmdir(temp);
    rmdir(outside);
    puts("workspace C tests passed");
    return 0;
}
