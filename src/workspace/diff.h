#ifndef WORKBENCH_DIFF_H
#define WORKBENCH_DIFF_H

#include <stddef.h>

#define WB_DIFF_MAX_LINES 256
#define WB_DIFF_MAX_OUTPUT (64u * 1024u)

/*
 * Produces a bounded unified-style line diff. Returns 1 on success, 0 when
 * input/output limits are exceeded or arguments are invalid. The output is
 * display-only; it is not a patch parser or an apply format.
 */
int wb_diff_unified(
    const char* original, size_t original_length,
    const char* proposed, size_t proposed_length,
    const char* original_label, const char* proposed_label,
    char* output, size_t output_capacity, size_t* output_length);

#endif
