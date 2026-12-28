#define _XOPEN_SOURCE 700
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "workspace/proposals.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void put_file(const char* path, const char* data, size_t length) {
    FILE* file = fopen(path, "wb");
    assert(file);
    assert(fwrite(data, 1, length, file) == length);
    assert(fclose(file) == 0);
}

int main(void) {
    char root[] = "/tmp/wbproposal-test-XXXXXX";
    char existing[1024], created[1024], readback[128];
    WbWorkspace workspace;
    WbProposalStore store;
    const WbProposal* proposal;
    uint32_t create_id = 0, update_id = 0;
    size_t length = 0;
    FILE* file;

    assert(mkdtemp(root));
    snprintf(existing, sizeof(existing), "%s/config.json", root);
    snprintf(created, sizeof(created), "%s/generated.txt", root);
    put_file(existing, "{\"enabled\":false}\n", 18);
    assert(wb_workspace_open(&workspace, root));

    wb_proposals_init(&store);
    assert(wb_proposals_stage_create(&store, &workspace, "generated.txt",
        "hello\n", 6, "Create generated output", &create_id) == WB_PROPOSAL_OK);
    assert(create_id != 0);
    assert(access(created, F_OK) != 0); /* Staging never writes the destination. */

    proposal = wb_proposals_get(&store, create_id);
    assert(proposal && proposal->kind == WB_PROPOSAL_CREATE);
    assert(proposal->original_content == NULL && proposal->original_length == 0);
    assert(proposal->proposed_length == 6);
    assert(!strcmp(proposal->proposed_content, "hello\n"));
    assert(proposal->proposed_hash == wb_proposals_hash64("hello\n", 6));
    assert(wb_proposals_render_diff(&store, create_id, readback, sizeof(readback), &length));
    assert(strstr(readback, "--- /dev/null\n"));
    assert(strstr(readback, "+hello\n"));
    /* Apply once; a repeated create must never replace the existing destination. */
    assert(wb_proposals_apply_create(&store, &workspace, create_id) == WB_PROPOSAL_OK);
    assert(wb_workspace_read_text(&workspace, "generated.txt", readback, sizeof(readback), &length));
    assert(length == 6 && !memcmp(readback, "hello\n", 6));
    assert(wb_proposals_apply_create(&store, &workspace, create_id) == WB_PROPOSAL_IO_ERROR);
    assert(wb_proposals_discard(&store, create_id));
    create_id = 0;
    assert(wb_proposals_stage_create(&store, &workspace, "generated.txt",
        "replacement", 11, "Must not replace existing file", &create_id) == WB_PROPOSAL_INVALID);
    assert(strstr(readback, "--- /dev/null\n"));
    assert(strstr(readback, "+hello\n"));

    assert(wb_proposals_stage_update(&store, &workspace, "config.json",
        "{\"enabled\":true}\n", 17, "Enable feature", &update_id) == WB_PROPOSAL_OK);
    proposal = wb_proposals_get(&store, update_id);
    assert(proposal && proposal->kind == WB_PROPOSAL_UPDATE);
    assert(proposal->original_length == 18);
    assert(!strcmp(proposal->original_content, "{\"enabled\":false}\n"));
    assert(!strcmp(proposal->proposed_content, "{\"enabled\":true}\n"));
    assert(proposal->original_hash == wb_proposals_hash64("{\"enabled\":false}\n", 18));
    assert(wb_proposals_render_diff(&store, update_id, readback, sizeof(readback), &length));
    assert(strstr(readback, "-{\"enabled\":false}\n"));
    assert(strstr(readback, "+{\"enabled\":true}\n"));

    file = fopen(existing, "rb");
    assert(file);
    assert(fread(readback, 1, sizeof(readback), file) == 18);
    fclose(file);
    assert(!memcmp(readback, "{\"enabled\":false}\n", 18)); /* Original is untouched. */

    assert(wb_proposals_stage_create(&store, &workspace, "../escape.txt",
        "x", 1, "invalid path", NULL) == WB_PROPOSAL_INVALID);
    assert(wb_proposals_stage_update(&store, &workspace, "missing.txt",
        "x", 1, "missing source", NULL) == WB_PROPOSAL_IO_ERROR);
    assert(wb_proposals_stage_create(&store, &workspace, "bad.txt",
        "a\0b", 3, "embedded nul", NULL) == WB_PROPOSAL_INVALID);

    assert(create_id == 0); /* The applied create proposal was explicitly discarded above. */
    assert(wb_proposals_get(&store, update_id));

    /* A changed source invalidates the staged proposal; it must not overwrite it. */
    put_file(existing, "{" "\"enabled\"" ":true}\n", 17);
    {
        char backup[WB_PATH_MAX];
        assert(wb_proposals_apply_update(&store, &workspace, update_id,
            backup, sizeof(backup)) == WB_PROPOSAL_IO_ERROR);
        file = fopen(existing, "rb");
        assert(file);
        assert(fread(readback, 1, sizeof(readback), file) == 17);
        fclose(file);
        assert(!memcmp(readback, "{" "\"enabled\"" ":true}\n", 17));
    }

    /* Restage against current bytes, then apply and verify the backup. */
    assert(wb_proposals_discard(&store, update_id));
    assert(wb_proposals_stage_update(&store, &workspace, "config.json",
        "{" "\"enabled\"" ":false}\n", 18, "Disable feature", &update_id) == WB_PROPOSAL_OK);
    {
        char backup[WB_PATH_MAX], backup_full[WB_PATH_MAX];
        size_t backup_length = 0;
        assert(wb_proposals_apply_update(&store, &workspace, update_id,
            backup, sizeof(backup)) == WB_PROPOSAL_OK);
        assert(wb_workspace_read_text(&workspace, "config.json",
            readback, sizeof(readback), &backup_length));
        assert(backup_length == 18);
        assert(!memcmp(readback, "{" "\"enabled\"" ":false}\n", 18));
        assert(wb_workspace_read_text(&workspace, backup,
            readback, sizeof(readback), &backup_length));
        assert(backup_length == 17);
        assert(!memcmp(readback, "{" "\"enabled\"" ":true}\n", 17));
        snprintf(backup_full, sizeof(backup_full), "%s/%s", root, backup);
        unlink(backup_full);
    }

    wb_proposals_dispose(&store);
    assert(!wb_proposals_get(&store, update_id));
    unlink(existing);
    unlink(created);
    rmdir(root);
    puts("proposal staging tests passed");
    return 0;
}
