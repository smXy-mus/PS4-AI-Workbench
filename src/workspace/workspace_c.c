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


static int wb_write_all(int fd, const char* data, size_t length) {
    size_t done = 0;
    while (done < length) {
        ssize_t n = write(fd, data + done, length - done);
        if (n <= 0) return 0;
        done += (size_t)n;
    }
    return 1;
}

int wb_workspace_replace_text(
    const WbWorkspace* ws,
    const char* relative_path,
    const char* expected_original,
    size_t expected_length,
    const char* new_content,
    size_t new_length,
    char* backup_relative,
    size_t backup_capacity) {

    char joined[WB_PATH_MAX], target[WB_PATH_MAX], backup_dir[WB_PATH_MAX];
    char backup_real[PATH_MAX], backup_template[WB_PATH_MAX + 32] = {0};
    char temp_template[WB_PATH_MAX + 32] = {0}, backup_name[WB_PATH_MAX];
    char parent[WB_PATH_MAX];
    struct stat link_st, old_st, backup_st;
    char* old_data = NULL;
    size_t done = 0;
    int source = -1, backup_fd = -1, temp_fd = -1, ok = 0;
    int n;
    char* slash;

    if (!ws || !relative_path || !expected_original || !new_content ||
        !backup_relative || backup_capacity == 0 ||
        expected_length > 1024u * 1024u || new_length > 1024u * 1024u ||
        memchr(expected_original, '\0', expected_length) ||
        memchr(new_content, '\0', new_length)) return 0;

    if (!wb_join(joined, sizeof(joined), ws->root, relative_path) ||
        lstat(joined, &link_st) != 0 || S_ISLNK(link_st.st_mode) ||
        !wb_resolve_existing(ws, relative_path, target, sizeof(target))) return 0;

    source = open(target, O_RDONLY);
    if (source < 0 || fstat(source, &old_st) != 0 || !S_ISREG(old_st.st_mode) ||
        old_st.st_size < 0 || (uint64_t)old_st.st_size > 1024u * 1024u ||
        (size_t)old_st.st_size != expected_length) goto cleanup;

    old_data = (char*)malloc(expected_length ? expected_length : 1);
    if (!old_data) goto cleanup;
    while (done < expected_length) {
        ssize_t r = read(source, old_data + done, expected_length - done);
        if (r <= 0) goto cleanup;
        done += (size_t)r;
    }
    if (memcmp(old_data, expected_original, expected_length) != 0) goto cleanup;
    close(source);
    source = -1;

    n = snprintf(backup_dir, sizeof(backup_dir), "%s/.wb-backups", ws->root);
    if (n < 0 || (size_t)n >= sizeof(backup_dir)) goto cleanup;
    if (mkdir(backup_dir, 0700) != 0 && errno != EEXIST) goto cleanup;
    if (lstat(backup_dir, &backup_st) != 0 || !S_ISDIR(backup_st.st_mode) ||
        S_ISLNK(backup_st.st_mode) || !realpath(backup_dir, backup_real) ||
        !wb_path_is_within(ws->root, backup_real)) goto cleanup;

    n = snprintf(backup_template, sizeof(backup_template), "%s/wb-XXXXXX", backup_real);
    if (n < 0 || (size_t)n >= sizeof(backup_template)) goto cleanup;
    backup_fd = mkstemp(backup_template);
    if (backup_fd < 0) goto cleanup;
    if (!wb_write_all(backup_fd, old_data, expected_length) || fsync(backup_fd) != 0)
        goto cleanup;
    if (close(backup_fd) != 0) { backup_fd = -1; goto cleanup; }
    backup_fd = -1;

    slash = strrchr(backup_template, '/');
    if (!slash || snprintf(backup_name, sizeof(backup_name), ".wb-backups/%s", slash + 1) >= (int)sizeof(backup_name) ||
        strlen(backup_name) + 1 > backup_capacity) goto cleanup;

    n = snprintf(temp_template, sizeof(temp_template), "%s.wbtmp-XXXXXX", target);
    if (n < 0 || (size_t)n >= sizeof(temp_template)) goto cleanup;
    temp_fd = mkstemp(temp_template);
    if (temp_fd < 0) goto cleanup;
    if (fchmod(temp_fd, old_st.st_mode & 0777) != 0 ||
        !wb_write_all(temp_fd, new_content, new_length) || fsync(temp_fd) != 0)
        goto cleanup;
    if (close(temp_fd) != 0) { temp_fd = -1; goto cleanup; }
    temp_fd = -1;
    if (rename(temp_template, target) != 0) goto cleanup;

    snprintf(parent, sizeof(parent), "%s", target);
    slash = strrchr(parent, '/');
    if (slash) {
        int dirfd;
        *slash = '\0';
        dirfd = open(parent, O_RDONLY);
        if (dirfd >= 0) { (void)fsync(dirfd); close(dirfd); }
    }
    memcpy(backup_relative, backup_name, strlen(backup_name) + 1);
    ok = 1;

cleanup:
    if (source >= 0) close(source);
    if (backup_fd >= 0) close(backup_fd);
    if (temp_fd >= 0) close(temp_fd);
    if (!ok && temp_template[0]) unlink(temp_template);
    free(old_data);
    return ok;
}


/* Walk each parent component from an opened workspace descriptor. openat() with
 * O_NOFOLLOW prevents a symlink swap from redirecting creation outside root. */
static int wb_open_parent_fd(const WbWorkspace* ws, const char* relative,
                             char* basename, size_t basename_capacity) {
    char copy[WB_PATH_MAX];
    char* cursor;
    char* slash;
    int dirfd;
    if (!ws || !relative || !wb_validate_relative(relative, 0) ||
        strlen(relative) >= sizeof(copy)) return -1;
    memcpy(copy, relative, strlen(relative) + 1);
    slash = strrchr(copy, '/');
    if (slash) {
        *slash = '\\0';
        if (strlen(slash + 1) + 1 > basename_capacity) return -1;
        memcpy(basename, slash + 1, strlen(slash + 1) + 1);
    } else {
        if (strlen(copy) + 1 > basename_capacity) return -1;
        memcpy(basename, copy, strlen(copy) + 1);
    }
    dirfd = open(ws->root, O_RDONLY | O_DIRECTORY);
    if (dirfd < 0) return -1;
    if (!slash) return dirfd;
    cursor = copy;
    while (*cursor) {
        char* next = strchr(cursor, '/');
        int child;
        if (next) *next = '\\0';
        child = openat(dirfd, cursor, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
        close(dirfd);
        if (child < 0) return -1;
        dirfd = child;
        if (!next) break;
        cursor = next + 1;
    }
    return dirfd;
}

int wb_workspace_create_text(
    const WbWorkspace* ws, const char* relative_path,
    const char* content, size_t content_length) {
    char basename[WB_PATH_MAX];
    int parent_fd, file_fd, ok = 0;
    if (!ws || !content || content_length > 1024u * 1024u ||
        (content_length && memchr(content, '\\0', content_length))) return 0;
    parent_fd = wb_open_parent_fd(ws, relative_path, basename, sizeof(basename));
    if (parent_fd < 0) return 0;
    file_fd = openat(parent_fd, basename,
                     O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
    if (file_fd >= 0) {
        if (wb_write_all(file_fd, content, content_length) &&
            fsync(file_fd) == 0) ok = 1;
        if (close(file_fd) != 0) ok = 0;
        if (!ok) (void)unlinkat(parent_fd, basename, 0);
        else (void)fsync(parent_fd);
    }
    close(parent_fd);
    return ok;
}
