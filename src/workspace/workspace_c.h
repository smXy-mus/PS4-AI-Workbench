#ifndef WORKBENCH_FS_H
#define WORKBENCH_FS_H

#include <stddef.h>
#include <stdint.h>

#ifndef WB_PATH_MAX
#define WB_PATH_MAX 1024
/* Create a new text file using descriptor-relative, no-follow path traversal.
 * Existing destinations are never replaced. */
int wb_workspace_create_text(
    const WbWorkspace* workspace, const char* relative_path,
    const char* content, size_t content_length);

#endif

typedef struct {
    char root[WB_PATH_MAX];
} WbWorkspace;

typedef struct {
    char path[WB_PATH_MAX]; /* workspace-relative, UTF-8 where supported */
    int is_directory;
    uint64_t size;
} WbEntry;

typedef int (*WbListCallback)(const WbEntry* entry, void* user);

/* Opens an existing directory as the only accessible workspace root. */
int wb_workspace_open(WbWorkspace* workspace, const char* root);

/* Lists one directory (non-recursive). callback returns 0 to stop early. */
int wb_workspace_list(
    const WbWorkspace* workspace,
    const char* relative_directory,
    size_t max_entries,
    WbListCallback callback,
    void* user);

/* Reads a regular text file. NUL bytes and files larger than capacity-1 are rejected. */
int wb_workspace_read_text(
    const WbWorkspace* workspace,
    const char* relative_path,
    char* output,
    size_t capacity,
    size_t* output_length);

/* Resolves a new destination without creating it. Existing files and path escapes are rejected. */
int wb_workspace_resolve_new(
    const WbWorkspace* workspace,
    const char* relative_path,
    char* output,
    size_t output_capacity);

/*
 * Atomically replaces a regular text file only if its current bytes still match
 * expected_original. A private backup is written under .wb-backups first.
 * Embedded NULs and content larger than 1 MiB are rejected.
 * On success backup_relative receives the workspace-relative backup path.
 */
int wb_workspace_replace_text(
    const WbWorkspace* workspace,
    const char* relative_path,
    const char* expected_original,
    size_t expected_length,
    const char* new_content,
    size_t new_length,
    char* backup_relative,
    size_t backup_capacity);

/* Returns 1 if a path is valid and contained in the workspace, otherwise 0. */
int wb_workspace_contains_existing(
    const WbWorkspace* workspace,
    const char* relative_path);

#endif
