#ifndef WORKBENCH_PROPOSALS_H
#define WORKBENCH_PROPOSALS_H

#include "workspace_c.h"
#include "diff.h"

#include <stddef.h>
#include <stdint.h>

#define WB_PROPOSAL_MAX_ITEMS 8
#define WB_PROPOSAL_MAX_CONTENT (1024u * 1024u)
#define WB_PROPOSAL_REASON_MAX 1000

typedef enum {
    WB_PROPOSAL_CREATE = 1,
    WB_PROPOSAL_UPDATE = 2
} WbProposalKind;

typedef struct {
    uint32_t id;
    WbProposalKind kind;
    char path[WB_PATH_MAX];
    char reason[WB_PROPOSAL_REASON_MAX + 1];
    uint64_t original_hash;
    uint64_t proposed_hash;
    size_t original_length;
    size_t proposed_length;
    char* original_content;
    char* proposed_content;
    int pending;
} WbProposal;

typedef struct {
    WbProposal items[WB_PROPOSAL_MAX_ITEMS];
    uint32_t next_id;
} WbProposalStore;

typedef enum {
    WB_PROPOSAL_OK = 1,
    WB_PROPOSAL_INVALID = 0,
    WB_PROPOSAL_FULL = -1,
    WB_PROPOSAL_NOT_FOUND = -2,
    WB_PROPOSAL_IO_ERROR = -3
} WbProposalResult;

/* Initializes an empty in-memory proposal queue. Call dispose before reinitializing. */
void wb_proposals_init(WbProposalStore* store);
void wb_proposals_dispose(WbProposalStore* store);

/* Capture original bytes and stage proposed UTF-8 text; no workspace file is modified. */
WbProposalResult wb_proposals_stage_create(
    WbProposalStore* store, const WbWorkspace* workspace,
    const char* path, const char* content, size_t content_length,
    const char* reason, uint32_t* proposal_id);

WbProposalResult wb_proposals_stage_update(
    WbProposalStore* store, const WbWorkspace* workspace,
    const char* path, const char* content, size_t content_length,
    const char* reason, uint32_t* proposal_id);

const WbProposal* wb_proposals_get(const WbProposalStore* store, uint32_t proposal_id);
int wb_proposals_discard(WbProposalStore* store, uint32_t proposal_id);

/* Render a proposal's captured before/after text; never modifies workspace files. */
int wb_proposals_render_diff(
    const WbProposalStore* store, uint32_t proposal_id,
    char* output, size_t output_capacity, size_t* output_length);

/* Apply one explicitly approved update proposal after byte-for-byte stale-source validation.
 * On success, writes a backup path; the proposal remains pending for audit/retry handling.
 * Create proposals are intentionally not applicable through this API yet.
 */
WbProposalResult wb_proposals_apply_update(
    const WbProposalStore* store, const WbWorkspace* workspace,
    uint32_t proposal_id, char* backup_relative, size_t backup_capacity);

/* Apply one explicitly approved create proposal. Existing destinations are never replaced. */
WbProposalResult wb_proposals_apply_create(
    const WbProposalStore* store, const WbWorkspace* workspace,
    uint32_t proposal_id);

/* Stable non-cryptographic fingerprints for stale-proposal detection and UI display. */
uint64_t wb_proposals_hash64(const char* bytes, size_t length);

#endif
