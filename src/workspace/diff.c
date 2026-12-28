#include "diff.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    const char* data;
    size_t length;
    int has_newline;
} WbDiffLine;

typedef struct {
    WbDiffLine lines[WB_DIFF_MAX_LINES];
    size_t count;
} WbDiffLines;

static int wb_diff_split(const char* text, size_t length, WbDiffLines* out) {
    size_t start = 0, i;
    if ((!text && length) || !out) return 0;
    out->count = 0;
    if (length == 0) return 1;
    for (i = 0; i < length; ++i) {
        if (text[i] == '\n') {
            if (out->count >= WB_DIFF_MAX_LINES) return 0;
            out->lines[out->count].data = text + start;
            out->lines[out->count].length = i - start;
            out->lines[out->count].has_newline = 1;
            ++out->count;
            start = i + 1;
        }
    }
    if (start < length) {
        if (out->count >= WB_DIFF_MAX_LINES) return 0;
        out->lines[out->count].data = text + start;
        out->lines[out->count].length = length - start;
        out->lines[out->count].has_newline = 0;
        ++out->count;
    }
    return 1;
}

static int wb_diff_line_equal(const WbDiffLine* a, const WbDiffLine* b) {
    return a->length == b->length && a->has_newline == b->has_newline &&
           (a->length == 0 || memcmp(a->data, b->data, a->length) == 0);
}

static int wb_diff_append(
    char* output, size_t capacity, size_t* used,
    const char* data, size_t length) {
    if (length > capacity - *used) return 0;
    if (length) memcpy(output + *used, data, length);
    *used += length;
    return 1;
}

static int wb_diff_append_line(
    char* output, size_t capacity, size_t* used,
    char prefix, const WbDiffLine* line) {
    static const char no_newline[] = "\\ No newline at end of file\n";
    if (!wb_diff_append(output, capacity, used, &prefix, 1) ||
        !wb_diff_append(output, capacity, used, line->data, line->length) ||
        !wb_diff_append(output, capacity, used, "\n", 1)) return 0;
    if (!line->has_newline &&
        !wb_diff_append(output, capacity, used, no_newline, sizeof(no_newline) - 1u))
        return 0;
    return 1;
}

static int wb_diff_append_label(
    char* output, size_t capacity, size_t* used,
    const char* prefix, const char* label) {
    size_t p = strlen(prefix), n;
    if (!label) label = "file";
    n = strlen(label);
    if (strchr(label, '\\n') || strchr(label, '\\r')) return 0;
    return wb_diff_append(output, capacity, used, prefix, p) &&
           wb_diff_append(output, capacity, used, label, n) &&
           wb_diff_append(output, capacity, used, "\n", 1);
}

int wb_diff_unified(
    const char* original, size_t original_length,
    const char* proposed, size_t proposed_length,
    const char* original_label, const char* proposed_label,
    char* output, size_t output_capacity, size_t* output_length) {
    WbDiffLines a, b;
    uint16_t lcs[WB_DIFF_MAX_LINES + 1][WB_DIFF_MAX_LINES + 1];
    size_t i, j, used = 0;
    char header[96];
    int n;

    if (output_length) *output_length = 0;
    if (!output || output_capacity == 0 ||
        (!original && original_length) || (!proposed && proposed_length) ||
        (original && memchr(original, '\0', original_length)) ||
        (proposed && memchr(proposed, '\0', proposed_length)) ||
        !wb_diff_split(original, original_length, &a) ||
        !wb_diff_split(proposed, proposed_length, &b)) return 0;

    for (i = a.count + 1; i-- > 0;) {
        for (j = b.count + 1; j-- > 0;) {
            if (i == a.count || j == b.count) lcs[i][j] = 0;
            else if (wb_diff_line_equal(&a.lines[i], &b.lines[j]))
                lcs[i][j] = (uint16_t)(1u + lcs[i + 1][j + 1]);
            else
                lcs[i][j] = lcs[i + 1][j] >= lcs[i][j + 1]
                    ? lcs[i + 1][j] : lcs[i][j + 1];
        }
    }

    if (!wb_diff_append_label(output, output_capacity, &used, "--- ", original_label) ||
        !wb_diff_append_label(output, output_capacity, &used, "+++ ", proposed_label))
        return 0;

    n = snprintf(header, sizeof(header), "@@ -1,%lu +1,%lu @@\n",
                 (unsigned long)a.count, (unsigned long)b.count);
    if (n < 0 || (size_t)n >= sizeof(header) ||
        !wb_diff_append(output, output_capacity, &used, header, (size_t)n)) return 0;

    i = 0;
    j = 0;
    while (i < a.count || j < b.count) {
        if (i < a.count && j < b.count &&
            wb_diff_line_equal(&a.lines[i], &b.lines[j])) {
            if (!wb_diff_append_line(output, output_capacity, &used, ' ', &a.lines[i]))
                return 0;
            ++i;
            ++j;
        } else if (i < a.count &&
                   (j == b.count || lcs[i + 1][j] >= lcs[i][j + 1])) {
            if (!wb_diff_append_line(output, output_capacity, &used, '-', &a.lines[i]))
                return 0;
            ++i;
        } else {
            if (!wb_diff_append_line(output, output_capacity, &used, '+', &b.lines[j]))
                return 0;
            ++j;
        }
    }

    if (used >= output_capacity) return 0;
    output[used] = '\0';
    if (output_length) *output_length = used;
    return 1;
}
