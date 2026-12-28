#define _XOPEN_SOURCE 700
#include "workspace_c.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

static int wb_path_is_within(const char* root, const char* candidate) {
    const size_t n = strlen(root);
    if (strncmp(root, candidate, n) != 0) return 0;
    if (n == 1 && root[0] == '/') return candidate[0] == '/';
    return candidate[n] == '\0' || candidate[n] == '/';
}

static int wb_validate_relative(const char* path, int allow_empty) {
    const char* p;
    if (!path) return 0;
    if (!path[0]) return allow_empty;
    if (path[0] == '/') return 0;
    if (strchr(path, '\\') || strchr(path, ':')) return 0;
    p = path;
    while (*p) {
        const char* start = p;
        size_t len;
        while (*p && *p != '/') ++p;
        len = (size_t)(p - start);
        if (!len || (len == 1 && start[0] == '.') ||
            (len == 2 && start[0] == '.' && start[1] == '.')) return 0;
        if (*p == '/') {
            ++p;
            if (!*p) return 0;
        }
    }
    return 1;
}

static int wb_join(char* out, size_t cap, const char* root, const char* rel) {
    int n;
    if (!rel || !rel[0]) n = snprintf(out, cap, "%s", root);
    else n = snprintf(out, cap, "%s/%s", root, rel);
    return n >= 0 && (size_t)n < cap;
}

static int wb_resolve_existing(
    const WbWorkspace* ws, const char* relative, char* out, size_t cap) {
    char joined[WB_PATH_MAX];
    char resolved[PATH_MAX];
    if (!ws || !wb_validate_relative(relative, 0)) return 0;
    if (!wb_join(joined, sizeof(joined), ws->root, relative)) return 0;
    if (!realpath(joined, resolved)) return 0;
    if (!wb_path_is_within(ws->root, resolved)) return 0;
    if (strlen(resolved) + 1 > cap) return 0;
    memcpy(out, resolved, strlen(resolved) + 1);
    return 1;
}

int wb_workspace_open(WbWorkspace* ws, const char* root) {
    char resolved[PATH_MAX];
    struct stat st;
    if (!ws || !root || !realpath(root, resolved)) return 0;
    if (stat(resolved, &st) != 0 || !S_ISDIR(st.st_mode)) return 0;
    if (strlen(resolved) + 1 > sizeof(ws->root)) return 0;
    memcpy(ws->root, resolved, strlen(resolved) + 1);
    return 1;
}

int wb_workspace_contains_existing(const WbWorkspace* ws, const char* relative) {
    char resolved[WB_PATH_MAX];
    return wb_resolve_existing(ws, relative, resolved, sizeof(resolved));
}

int wb_workspace_list(
    const WbWorkspace* ws,
    const char* relative_directory,
    size_t max_entries,
    WbListCallback callback,
    void* user) {

    char directory[WB_PATH_MAX];
    DIR* dir;
    struct dirent* item;
    size_t count = 0;

    if (!ws || !callback || !wb_validate_relative(relative_directory ? relative_directory : "", 1))
        return -1;

    if (!relative_directory || !relative_directory[0]) {
        if (snprintf(directory, sizeof(directory), "%s", ws->root) >= (int)sizeof(directory)) return -1;
    } else if (!wb_resolve_existing(ws, relative_directory, directory, sizeof(directory))) {
        return -1;
    }

    dir = opendir(directory);
    if (!dir) return -1;

    while (count < max_entries && (item = readdir(dir)) != NULL) {
        char full[WB_PATH_MAX];
        struct stat st;
        WbEntry entry;
        int n;

        if (!strcmp(item->d_name, ".") || !strcmp(item->d_name, "..")) continue;
        n = snprintf(full, sizeof(full), "%s/%s", directory, item->d_name);
        if (n < 0 || (size_t)n >= sizeof(full)) continue;
        if (lstat(full, &st) != 0 || S_ISLNK(st.st_mode)) continue;

        memset(&entry, 0, sizeof(entry));
        if (relative_directory && relative_directory[0])
            n = snprintf(entry.path, sizeof(entry.path), "%s/%s", relative_directory, item->d_name);
        else
            n = snprintf(entry.path, sizeof(entry.path), "%s", item->d_name);
        if (n < 0 || (size_t)n >= sizeof(entry.path)) continue;

        entry.is_directory = S_ISDIR(st.st_mode) ? 1 : 0;
        entry.size = entry.is_directory ? 0 : (uint64_t)st.st_size;
        ++count;
        if (!callback(&entry, user)) break;
    }

    closedir(dir);
    return (int)count;
}

int wb_workspace_read_text(
    const WbWorkspace* ws,
    const char* relative_path,
    char* output,
    size_t capacity,
    size_t* output_length) {

    char resolved[WB_PATH_MAX];
    struct stat st;
    size_t done = 0;
    int fd;

    if (output_length) *output_length = 0;
    if (!output || capacity < 1 || !wb_resolve_existing(ws, relative_path, resolved, sizeof(resolved)))
        return 0;

    fd = open(resolved, O_RDONLY);
    if (fd < 0) return 0;
    if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) ||
        st.st_size < 0 || (uint64_t)st.st_size >= (uint64_t)capacity) {
        close(fd);
        return 0;
    }

    while (done < (size_t)st.st_size) {
        ssize_t n = read(fd, output + done, (size_t)st.st_size - done);
        if (n <= 0) {
            close(fd);
            return 0;
        }
        if (memchr(output + done, '\0', (size_t)n)) {
            close(fd);
            return 0;
        }
        done += (size_t)n;
    }
    close(fd);
    output[done] = '\0';
    if (output_length) *output_length = done;
    return 1;
}

int wb_workspace_resolve_new(
    const WbWorkspace* ws,
    const char* relative_path,
    char* output,
    size_t output_capacity) {

    char parent_rel[WB_PATH_MAX];
    char parent_joined[WB_PATH_MAX];
    char parent_real[PATH_MAX];
    const char* slash;
    const char* base;
    struct stat st;
    size_t parent_len;
    int n;

    if (!ws || !output || !wb_validate_relative(relative_path, 0)) return 0;
    slash = strrchr(relative_path, '/');
    base = slash ? slash + 1 : relative_path;
    if (!base[0] || !strcmp(base, ".") || !strcmp(base, "..")) return 0;

    if (slash) {
        parent_len = (size_t)(slash - relative_path);
        if (parent_len >= sizeof(parent_rel)) return 0;
        memcpy(parent_rel, relative_path, parent_len);
        parent_rel[parent_len] = '\0';
    } else {
        parent_rel[0] = '\0';
    }

    if (!wb_join(parent_joined, sizeof(parent_joined), ws->root, parent_rel)) return 0;
    if (!realpath(parent_joined, parent_real) || !wb_path_is_within(ws->root, parent_real)) return 0;
    if (stat(parent_real, &st) != 0 || !S_ISDIR(st.st_mode)) return 0;

    n = snprintf(output, output_capacity, "%s/%s", parent_real, base);
    if (n < 0 || (size_t)n >= output_capacity) return 0;
    if (lstat(output, &st) == 0 || errno != ENOENT) {
        output[0] = '\0';
        return 0;
    }
    return 1;
}
