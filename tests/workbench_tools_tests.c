#define _XOPEN_SOURCE 700
#include "workbench_tools.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void write_file(const char *path, const char *text) {
    FILE *f = fopen(path, "wb");
    assert(f != NULL);
    assert(fwrite(text, 1, strlen(text), f) == strlen(text));
    assert(fclose(f) == 0);
}

static void run_tool(const WbWorkspace *ws, WbProposalStore *store,
                     const char *name, const char *args, char *out, size_t cap) {
    assert(wb_tools_dispatch(ws, store, name, args, out, cap) == 1);
}

int main(void) {
    char root[] = "/tmp/wb-tools-XXXXXX";
    char nested[512], file[512], out[131072];
    WbWorkspace ws;
    WbProposalStore store;
    const WbProposal *proposal;

    assert(mkdtemp(root) != NULL);
    assert(snprintf(nested, sizeof(nested), "%s/sub", root) > 0);
    assert(mkdir(nested, 0700) == 0);
    {
        char backup_dir[512], backup_file[512];
        assert(snprintf(backup_dir, sizeof(backup_dir), "%s/.wb-backups", root) > 0);
        assert(mkdir(backup_dir, 0700) == 0);
        assert(snprintf(backup_file, sizeof(backup_file), "%s/old.txt", backup_dir) > 0);
        write_file(backup_file, "private backup");
    }
    assert(snprintf(file, sizeof(file), "%s/a.txt", nested) > 0);
    write_file(file, "first line\nneedle is here\nlast line\n");
    assert(wb_workspace_open(&ws, root));
    wb_proposals_init(&store);

    run_tool(&ws, &store, "list_workspace_files",
             "{\"directory\":\"\",\"recursive\":false,\"max_entries\":20}", out, sizeof(out));
    assert(strstr(out, "\"path\":\"sub\"") != NULL);
    assert(strstr(out, "sub/a.txt") == NULL);

    run_tool(&ws, &store, "list_workspace_files",
             "{\"directory\":\"\",\"recursive\":true,\"max_entries\":20}", out, sizeof(out));
    assert(strstr(out, "sub/a.txt") != NULL);

    run_tool(&ws, &store, "read_workspace_file",
             "{\"path\":\"sub/a.txt\",\"max_bytes\":1024}", out, sizeof(out));
    assert(strstr(out, "needle is here") != NULL);

    run_tool(&ws, &store, "search_workspace_text",
             "{\"query\":\"needle\",\"directory\":\"\",\"max_matches\":10,\"extension\":\".txt\"}", out, sizeof(out));
    assert(strstr(out, "\"line\":2") != NULL);
    assert(strstr(out, "needle is here") != NULL);

    run_tool(&ws, &store, "propose_create_file",
             "{\"path\":\"created.txt\",\"content\":\"hello\\nworld\",\"reason\":\"test create\"}", out, sizeof(out));
    assert(strstr(out, "\"status\":\"awaiting_review\"") != NULL);
    proposal = wb_proposals_get(&store, 1);
    assert(proposal != NULL && proposal->kind == WB_PROPOSAL_CREATE);
    assert(access("/tmp/this-file-must-not-exist", F_OK) != 0);
    {
        char created[512];
        assert(snprintf(created, sizeof(created), "%s/created.txt", root) > 0);
        assert(access(created, F_OK) != 0); /* staging must not write */
    }

    run_tool(&ws, &store, "propose_update_file",
             "{\"path\":\"sub/a.txt\",\"content\":\"replacement\",\"reason\":\"test update\"}", out, sizeof(out));
    assert(strstr(out, "\"status\":\"awaiting_review\"") != NULL);
    proposal = wb_proposals_get(&store, 2);
    assert(proposal != NULL && proposal->kind == WB_PROPOSAL_UPDATE);

    run_tool(&ws, &store, "propose_create_file",
             "{\"path\":\"../escape.txt\",\"content\":\"no\",\"reason\":\"invalid path\"}", out, sizeof(out));
    assert(strstr(out, "\"ok\":false") != NULL);

    run_tool(&ws, &store, "read_workspace_file",
             "{\"path\":\".wb-backups/old.txt\"}", out, sizeof(out));
    assert(strstr(out, "\"ok\":false") != NULL);

    run_tool(&ws, &store, "list_workspace_files",
             "{\"directory\":\"\",\"recursive\":false,\"extra\":1}", out, sizeof(out));
    assert(strstr(out, "\"ok\":false") != NULL);

    run_tool(&ws, &store, "list_workspace_files",
             "{\"directory\":\"\",\"directory\":\"sub\"}", out, sizeof(out));
    assert(strstr(out, "Invalid JSON arguments") != NULL);

    run_tool(&ws, &store, "propose_create_file",
             "{\"path\":\"bad.txt\",\"content\":\"\\u0000\",\"reason\":\"nul\"}", out, sizeof(out));
    assert(strstr(out, "\"ok\":false") != NULL);

    assert(wb_tools_dispatch(&ws, &store, "read_workspace_file",
             "{\"path\":\"sub/a.txt\"}", out, 16) == 0);

    run_tool(&ws, &store, "unknown_tool", "{}", out, sizeof(out));
    assert(strstr(out, "not allowlisted") != NULL);

    run_tool(&ws, &store, "search_workspace_text",
             "{\"query\":\"needle\",\"directory\":\".wb-backups\",\"max_matches\":10}", out, sizeof(out));
    assert(strstr(out, "\"ok\":false") != NULL);

    run_tool(&ws, &store, "list_workspace_files",
    run_tool(&ws, &store, "list_workspace_files",
             "{\"directory\":\"\",\"max_entries\":01}", out, sizeof(out));
    assert(strstr(out, "Invalid list arguments") != NULL);
    run_tool(&ws, &store, "list_workspace_files",
             "{\"directory\":\"\",\"max_entries\":999999999999999999999999}", out, sizeof(out));
    assert(strstr(out, "Invalid list arguments") != NULL);


    wb_proposals_dispose(&store);
    unlink(file);
    rmdir(nested);
    {
        char backup_file[512], backup_dir[512];
        assert(snprintf(backup_file, sizeof(backup_file), "%s/.wb-backups/old.txt", root) > 0);
        assert(snprintf(backup_dir, sizeof(backup_dir), "%s/.wb-backups", root) > 0);
        unlink(backup_file);
        rmdir(backup_dir);
    }
    {
        char created[512];
        assert(snprintf(created, sizeof(created), "%s/created.txt", root) > 0);
        unlink(created);
    }
    rmdir(root);
    return 0;
}
