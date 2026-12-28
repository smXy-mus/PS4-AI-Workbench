#include "proposals.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int wb_proposal_text_valid(const char* content, size_t length) {
    return content != NULL && length <= WB_PROPOSAL_MAX_CONTENT &&
           (length == 0 || memchr(content, '\0', length) == NULL);
}

static int wb_proposal_reason_valid(const char* reason) {
    size_t n;
    if (!reason) return 0;
    n = strlen(reason);
    return n > 0 && n <= WB_PROPOSAL_REASON_MAX;
}

static WbProposal* wb_proposal_slot(WbProposalStore* store) {
    size_t i;
    if (!store) return NULL;
    for (i = 0; i < WB_PROPOSAL_MAX_ITEMS; ++i)
        if (!store->items[i].pending) return &store->items[i];
    return NULL;
}

static void wb_proposal_clear(WbProposal* item) {
    if (!item) return;
    free(item->original_content);
    free(item->proposed_content);
    memset(item, 0, sizeof(*item));
}

uint64_t wb_proposals_hash64(const char* bytes, size_t length) {
    /* FNV-1a 64-bit: integrity fingerprint, not a cryptographic signature. */
    uint64_t hash = UINT64_C(14695981039346656037);
    size_t i;
    if (!bytes && length) return 0;
    for (i = 0; i < length; ++i) {
        hash ^= (unsigned char)bytes[i];
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}

void wb_proposals_init(WbProposalStore* store) {
    if (!store) return;
    memset(store, 0, sizeof(*store));
    store->next_id = 1;
}

void wb_proposals_dispose(WbProposalStore* store) {
    size_t i;
    if (!store) return;
    for (i = 0; i < WB_PROPOSAL_MAX_ITEMS; ++i)
        wb_proposal_clear(&store->items[i]);
    store->next_id = 1;
}

static WbProposalResult wb_proposal_stage(
    WbProposalStore* store, const WbWorkspace* workspace,
    WbProposalKind kind, const char* path,
    const char* content, size_t content_length,
    const char* reason, uint32_t* proposal_id) {
    WbProposal* slot;
    char resolved[WB_PATH_MAX];
    char* original = NULL;
    char* proposed = NULL;
    size_t original_length = 0;

    if (proposal_id) *proposal_id = 0;
    if (!store || !workspace || !path || !path[0] ||
        !wb_proposal_text_valid(content, content_length) ||
        !wb_proposal_reason_valid(reason)) return WB_PROPOSAL_INVALID;

    slot = wb_proposal_slot(store);
    if (!slot) return WB_PROPOSAL_FULL;

    if (kind == WB_PROPOSAL_CREATE) {
        if (!wb_workspace_resolve_new(workspace, path, resolved, sizeof(resolved)))
            return WB_PROPOSAL_INVALID;
    } else if (kind == WB_PROPOSAL_UPDATE) {
        original = (char*)malloc(WB_PROPOSAL_MAX_CONTENT + 1u);
        if (!original) return WB_PROPOSAL_IO_ERROR;
        if (!wb_workspace_read_text(workspace, path, original,
                                    WB_PROPOSAL_MAX_CONTENT + 1u,
                                    &original_length)) {
            free(original);
            return WB_PROPOSAL_IO_ERROR;
        }
    } else {
        return WB_PROPOSAL_INVALID;
    }

    proposed = (char*)malloc(content_length + 1u);
    if (!proposed) {
        free(original);
        return WB_PROPOSAL_IO_ERROR;
    }
    if (content_length) memcpy(proposed, content, content_length);
    proposed[content_length] = '\0';

    memset(slot, 0, sizeof(*slot));
    slot->id = store->next_id++;
    if (store->next_id == 0) store->next_id = 1;
    slot->kind = kind;
    if (strlen(path) >= sizeof(slot->path)) {
        free(original);
        free(proposed);
        memset(slot, 0, sizeof(*slot));
        return WB_PROPOSAL_INVALID;
    }
    memcpy(slot->path, path, strlen(path) + 1u);
    memcpy(slot->reason, reason, strlen(reason) + 1u);
    slot->original_content = original;
    slot->proposed_content = proposed;
    slot->original_length = original_length;
    slot->proposed_length = content_length;
    slot->original_hash = original ? wb_proposals_hash64(original, original_length) : 0;
    slot->proposed_hash = wb_proposals_hash64(proposed, content_length);
    slot->pending = 1;
    if (proposal_id) *proposal_id = slot->id;
    return WB_PROPOSAL_OK;
}

WbProposalResult wb_proposals_stage_create(
    WbProposalStore* store, const WbWorkspace* workspace,
    const char* path, const char* content, size_t content_length,
    const char* reason, uint32_t* proposal_id) {
    return wb_proposal_stage(store, workspace, WB_PROPOSAL_CREATE, path,
                             content, content_length, reason, proposal_id);
}

WbProposalResult wb_proposals_stage_update(
    WbProposalStore* store, const WbWorkspace* workspace,
    const char* path, const char* content, size_t content_length,
    const char* reason, uint32_t* proposal_id) {
    return wb_proposal_stage(store, workspace, WB_PROPOSAL_UPDATE, path,
                             content, content_length, reason, proposal_id);
}

const WbProposal* wb_proposals_get(const WbProposalStore* store, uint32_t proposal_id) {
    size_t i;
    if (!store || !proposal_id) return NULL;
    for (i = 0; i < WB_PROPOSAL_MAX_ITEMS; ++i)
        if (store->items[i].pending && store->items[i].id == proposal_id)
            return &store->items[i];
    return NULL;
}

int wb_proposals_discard(WbProposalStore* store, uint32_t proposal_id) {
    size_t i;
    if (!store || !proposal_id) return 0;
    for (i = 0; i < WB_PROPOSAL_MAX_ITEMS; ++i) {
        if (store->items[i].pending && store->items[i].id == proposal_id) {
            wb_proposal_clear(&store->items[i]);
            return 1;
        }
    }
    return 0;
}

int wb_proposals_render_diff(
    const WbProposalStore* store, uint32_t proposal_id,
    char* output, size_t output_capacity, size_t* output_length) {
    const WbProposal* proposal = wb_proposals_get(store, proposal_id);
    const char* original_label;
    char proposed_label[WB_PATH_MAX + 16];
    int n;
    if (!proposal || !output || output_capacity == 0) return 0;
    original_label = proposal->kind == WB_PROPOSAL_CREATE
        ? "/dev/null" : proposal->path;
    n = snprintf(proposed_label, sizeof(proposed_label), "%s (proposed)", proposal->path);
    if (n < 0 || (size_t)n >= sizeof(proposed_label)) return 0;
    return wb_diff_unified(
        proposal->original_content ? proposal->original_content : "",
        proposal->original_length,
        proposal->proposed_content, proposal->proposed_length,
        original_label, proposed_label,
        output, output_capacity, output_length);
}

 
WbProposalResult wb_proposals_apply_update(
    const WbProposalStore* store, const WbWorkspace* workspace,
    uint32_t proposal_id, char* backup_relative, size_t backup_capacity) {
    const WbProposal* proposal = wb_proposals_get(store, proposal_id);
    if (!proposal || !workspace || !backup_relative || backup_capacity == 0)
        return WB_PROPOSAL_INVALID;
    if (proposal->kind != WB_PROPOSAL_UPDATE || !proposal->original_content)
        return WB_PROPOSAL_INVALID;

    /* The workspace layer re-reads the target and compares the captured original
       immediately before its backup + atomic replacement sequence. */
    if (!wb_workspace_replace_text(
            workspace, proposal->path,
            proposal->original_content, proposal->original_length,
            proposal->proposed_content, proposal->proposed_length,
            backup_relative, backup_capacity))
        return WB_PROPOSAL_IO_ERROR;
    return WB_PROPOSAL_OK;
}


WbProposalResult wb_proposals_apply_create(
    const WbProposalStore* store, const WbWorkspace* workspace,
    uint32_t proposal_id) {
    const WbProposal* proposal = wb_proposals_get(store, proposal_id);
    if (!proposal || !workspace || proposal->kind != WB_PROPOSAL_CREATE ||
        proposal->original_content != NULL) return WB_PROPOSAL_INVALID;
    if (!wb_workspace_create_text(workspace, proposal->path,
            proposal->proposed_content, proposal->proposed_length))
        return WB_PROPOSAL_IO_ERROR;
    return WB_PROPOSAL_OK;
}
