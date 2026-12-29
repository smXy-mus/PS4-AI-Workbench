#include "workbench_tools.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WB_TOOL_MAX_ARGS (1024u * 1024u)
#define WB_TOOL_MAX_FIELDS 8
#define WB_TOOL_READ_MAX 65536u
#define WB_TOOL_SEARCH_FILE_MAX 65536u
#define WB_TOOL_SEARCH_DEPTH 8

typedef struct {
    const char *p;
    size_t n, i;
} Parser;

typedef struct {
    char key[32];
    char *value;
    size_t length;
    int type; /* 1 string, 2 integer, 3 boolean */
    long number;
    int boolean;
} Field;

typedef struct {
    char *p;
    size_t n, cap;
    int failed;
} Writer;

static void writer_add(Writer *w, const char *p, size_t n) {
    if (w->failed || n > w->cap - w->n - 1) { w->failed = 1; return; }
    memcpy(w->p + w->n, p, n);
    w->n += n;
    w->p[w->n] = 0;
}

static void writer_str(Writer *w, const char *s) { writer_add(w, s, strlen(s)); }

static void writer_json(Writer *w, const char *s, size_t n) {
    size_t i;
    writer_str(w, "\"");
    for (i = 0; i < n && !w->failed; ++i) {
        unsigned char c = (unsigned char)s[i];
        if (c == '"' || c == '\\') {
            char b[2] = {'\\', (char)c}; writer_add(w, b, 2);
        } else if (c == '\n') writer_str(w, "\\n");
        else if (c == '\r') writer_str(w, "\\r");
        else if (c == '\t') writer_str(w, "\\t");
        else if (c < 0x20) {
            char b[7]; snprintf(b, sizeof(b), "\\u%04x", c); writer_add(w, b, 6);
        } else writer_add(w, (const char *)&s[i], 1);
    }
    writer_str(w, "\"");
}

static void ws(Parser *p) {
    while (p->i < p->n && isspace((unsigned char)p->p[p->i])) ++p->i;
}

static int hex4(Parser *p, unsigned *v) {
    unsigned x = 0; int i;
    if (p->n - p->i < 4) return 0;
    for (i = 0; i < 4; ++i) {
        char c = p->p[p->i++]; int d;
        if (c >= '0' && c <= '9') d = c - '0';
        else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
        else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
        else return 0;
        x = (x << 4) | (unsigned)d;
    }
    *v = x; return 1;
}

static int put_utf8(char *out, size_t cap, size_t *n, unsigned cp) {
    unsigned char b[4]; size_t k;
    if (cp == 0) return 0;
    if (cp <= 0x7f) b[0] = (unsigned char)cp, k = 1;
    else if (cp <= 0x7ff) b[0] = 0xc0 | (cp >> 6), b[1] = 0x80 | (cp & 63), k = 2;
    else if (cp <= 0xffff) b[0] = 0xe0 | (cp >> 12), b[1] = 0x80 | ((cp >> 6) & 63), b[2] = 0x80 | (cp & 63), k = 3;
    else if (cp <= 0x10ffff) b[0] = 0xf0 | (cp >> 18), b[1] = 0x80 | ((cp >> 12) & 63), b[2] = 0x80 | ((cp >> 6) & 63), b[3] = 0x80 | (cp & 63), k = 4;
    else return 0;
    if (*n + k >= cap) return 0;
    memcpy(out + *n, b, k); *n += k; return 1;
}

static char *parse_string(Parser *p, size_t *length) {
    char *out; size_t cap = p->n + 1, n = 0;
    if (p->i >= p->n || p->p[p->i++] != '"') return NULL;
    out = (char *)malloc(cap ? cap : 1);
    if (!out) return NULL;
    while (p->i < p->n) {
        unsigned char c = (unsigned char)p->p[p->i++];
        if (c == '"') { out[n] = 0; *length = n; return out; }
        if (c < 0x20) break;
        if (c != '\\') { out[n++] = (char)c; continue; }
        if (p->i >= p->n) break;
        c = (unsigned char)p->p[p->i++];
        if (c == '"' || c == '\\' || c == '/') out[n++] = (char)c;
        else if (c == 'n') out[n++] = '\n';
        else if (c == 'r') out[n++] = '\r';
        else if (c == 't') out[n++] = '\t';
        else if (c == 'b') out[n++] = '\b';
        else if (c == 'f') out[n++] = '\f';
        else if (c == 'u') {
            unsigned cp, lo;
            if (!hex4(p, &cp)) break;
            if (cp >= 0xd800 && cp <= 0xdbff) {
                if (p->n - p->i < 6 || p->p[p->i] != '\\' || p->p[p->i + 1] != 'u') break;
                p->i += 2;
                if (!hex4(p, &lo) || lo < 0xdc00 || lo > 0xdfff) break;
                cp = 0x10000 + ((cp - 0xd800) << 10) + (lo - 0xdc00);
            } else if (cp >= 0xdc00 && cp <= 0xdfff) break;
            if (!put_utf8(out, cap, &n, cp)) break;
        } else break;
    }
    free(out); return NULL;
}

static int parse_args(const char *json, Field *fields, size_t *count) {
    Parser p; size_t used = 0;
    if (!json) return 0;
    p.p = json; p.n = strlen(json); p.i = 0;
    if (p.n == 0 || p.n > WB_TOOL_MAX_ARGS) return 0;
    ws(&p);
    if (p.i >= p.n || p.p[p.i++] != '{') return 0;
    ws(&p);
    if (p.i < p.n && p.p[p.i] == '}') { ++p.i; ws(&p); *count = 0; return p.i == p.n; }
    while (used < WB_TOOL_MAX_FIELDS) {
        size_t key_n = 0, value_n = 0;
        Field *f = &fields[used];
        char *key = parse_string(&p, &key_n);
        if (!key || key_n == 0 || key_n >= sizeof(f->key)) { free(key); return 0; }
        memcpy(f->key, key, key_n + 1); free(key);
        { size_t j; for (j = 0; j < used; ++j) if (!strcmp(fields[j].key, f->key)) return 0; }
        ws(&p);
        if (p.i >= p.n || p.p[p.i++] != ':') return 0;
        ws(&p);
        if (p.i < p.n && p.p[p.i] == '"') {
            f->value = parse_string(&p, &value_n);
            if (!f->value) return 0;
            f->length = value_n; f->type = 1;
        } else if (p.i < p.n && (p.p[p.i] == 't' || p.p[p.i] == 'f')) {
            f->type = 3; f->boolean = p.p[p.i] == 't';
            if (p.n - p.i >= 4 && !memcmp(p.p + p.i, "true", 4) && f->boolean) p.i += 4;
            else if (p.n - p.i >= 5 && !memcmp(p.p + p.i, "false", 5) && !f->boolean) p.i += 5;
            else return 0;
        } else if (p.i < p.n && (p.p[p.i] == '-' || isdigit((unsigned char)p.p[p.i]))) {
            char *end; long v;
            size_t start = p.i;
            if (p.p[p.i] == '-') ++p.i;
            if (p.i >= p.n || !isdigit((unsigned char)p.p[p.i])) return 0;
            if (p.p[p.i] == '0') {
                ++p.i;
                if (p.i < p.n && isdigit((unsigned char)p.p[p.i])) return 0;
            } else {
                while (p.i < p.n && isdigit((unsigned char)p.p[p.i])) ++p.i;
            }
            if (p.i - start > 20) return 0;
            {
                char b[24];
                memcpy(b, p.p + start, p.i - start);
                b[p.i - start] = 0;
                errno = 0;
                v = strtol(b, &end, 10);
                if (errno == ERANGE || *end) return 0;
            }
            f->type = 2; f->number = v;
        } else return 0;
        ++used; *count = used; ws(&p);
        if (p.i < p.n && p.p[p.i] == ',') { ++p.i; ws(&p); continue; }
        if (p.i < p.n && p.p[p.i] == '}') { ++p.i; ws(&p); *count = used; return p.i == p.n; }
        return 0;
    }
    return 0;
}

static const Field *field(const Field *f, size_t n, const char *key) {
    size_t i; for (i = 0; i < n; ++i) if (!strcmp(f[i].key, key)) return &f[i];
    return NULL;
}

static int fields_allowed(const Field *f, size_t n, const char *const *allowed, size_t count) {
    size_t i, j;
    for (i = 0; i < n; ++i) {
        for (j = 0; j < count; ++j) if (!strcmp(f[i].key, allowed[j])) break;
        if (j == count) return 0;
    }
    return 1;
}

static const char *string_field(const Field *f, size_t n, const char *key, int required) {
    const Field *v = field(f, n, key);
    return v && v->type == 1 ? v->value : (!v && !required ? "" : NULL);
}

static long number_field(const Field *f, size_t n, const char *key, long fallback, int *ok) {
    const Field *v = field(f, n, key);
    if (!v) return fallback;
    if (v->type != 2) { *ok = 0; return fallback; }
    return v->number;
}

static int bool_field(const Field *f, size_t n, const char *key, int fallback, int *ok) {
    const Field *v = field(f, n, key);
    if (!v) return fallback;
    if (v->type != 3) { *ok = 0; return fallback; }
    return v->boolean;
}

static void result_error(Writer *w, const char *message) {
    writer_str(w, "{\"ok\":false,\"error\":");
    writer_json(w, message, strlen(message));
    writer_str(w, "}");
}

static void result_ok(Writer *w) { writer_str(w, "{\"ok\":true,\"result\":"); }

typedef struct {
    const WbWorkspace *workspace;
    Writer *writer;
    size_t limit, count;
    int depth;
    int first;
    int recursive;
} ListContext;

static int is_internal_path(const char *path) {
    const char *p = path;
    while (*p) {
        const char *start = p;
        size_t n;
        while (*p && *p != '/') ++p;
        n = (size_t)(p - start);
        if (n == 11 && !memcmp(start, ".wb-backups", 11)) return 1;
        if (*p == '/') ++p;
    }
    return 0;
}

static int list_cb(const WbEntry *entry, void *opaque) {
    ListContext *ctx = (ListContext *)opaque;
    if (ctx->count >= ctx->limit) return 0;
    if (is_internal_path(entry->path)) return 1;
    if (!ctx->first) writer_str(ctx->writer, ",");
    ctx->first = 0;
    writer_str(ctx->writer, "{\"path\":");
    writer_json(ctx->writer, entry->path, strlen(entry->path));
    writer_str(ctx->writer, ",\"type\":");
    writer_json(ctx->writer, entry->is_directory ? "directory" : "file",
                entry->is_directory ? 9 : 4);
    if (!entry->is_directory) { writer_str(ctx->writer, ",\"size\":"); { char b[32]; snprintf(b, sizeof(b), "%llu", (unsigned long long)entry->size); writer_str(ctx->writer, b); } }
    writer_str(ctx->writer, "}");
    ++ctx->count;
    if (ctx->writer->failed) return 0;
    if (ctx->recursive && entry->is_directory && ctx->depth < WB_TOOL_SEARCH_DEPTH) {
        ListContext child = *ctx;
        child.depth = ctx->depth + 1;
        if (ctx->count < ctx->limit) (void)wb_workspace_list(ctx->workspace, entry->path, ctx->limit - ctx->count, list_cb, &child);
        ctx->count = child.count;
        ctx->first = child.first;
    }
    return ctx->count < ctx->limit;
}

typedef struct {
    const WbWorkspace *workspace;
    Writer *writer;
    const char *query, *extension;
    size_t query_n, limit, count, visited;
    int depth, first;
} SearchContext;

static int extension_matches(const char *path, const char *extension) {
    const char *dot;
    if (!extension || !extension[0]) return 1;
    dot = strrchr(path, '.');
    return dot && !strcmp(dot, extension);
}

static int contains_bytes(const char *haystack, size_t haystack_n, const char *needle, size_t needle_n) {
    size_t i;
    if (!needle_n) return 1;
    if (needle_n > haystack_n) return 0;
    for (i = 0; i <= haystack_n - needle_n; ++i)
        if (haystack[i] == needle[0] && !memcmp(haystack + i, needle, needle_n)) return 1;
    return 0;
}

static int search_cb(const WbEntry *entry, void *opaque) {
    SearchContext *ctx = (SearchContext *)opaque;
    if (ctx->count >= ctx->limit || ctx->visited >= 1024) return 0;
    ++ctx->visited;
    if (is_internal_path(entry->path)) return 1;
    if (entry->is_directory) {
        if (ctx->depth < WB_TOOL_SEARCH_DEPTH) {
            SearchContext child = *ctx;
            child.depth = ctx->depth + 1;
            if (ctx->count < ctx->limit) (void)wb_workspace_list(ctx->workspace, entry->path, 200, search_cb, &child);
            ctx->count = child.count; ctx->first = child.first; ctx->visited = child.visited;
        }
        return ctx->count < ctx->limit;
    }
    if (entry->size > WB_TOOL_SEARCH_FILE_MAX || !extension_matches(entry->path, ctx->extension)) return 1;
    {
        char *buffer = (char *)malloc(WB_TOOL_SEARCH_FILE_MAX + 1u);
        size_t length = 0, pos = 0, line_number = 1;
        if (!buffer) return 0;
        if (!wb_workspace_read_text(ctx->workspace, entry->path, buffer, WB_TOOL_SEARCH_FILE_MAX + 1u, &length)) { free(buffer); return 1; }
        while (pos < length && ctx->count < ctx->limit) {
            size_t end = pos;
            while (end < length && buffer[end] != '\n') ++end;
            if (contains_bytes(buffer + pos, end - pos, ctx->query, ctx->query_n)) {
                if (!ctx->first) writer_str(ctx->writer, ",");
                ctx->first = 0;
                writer_str(ctx->writer, "{\"path\":"); writer_json(ctx->writer, entry->path, strlen(entry->path));
                writer_str(ctx->writer, ",\"line\":"); { char b[24]; snprintf(b, sizeof(b), "%lu", (unsigned long)line_number); writer_str(ctx->writer, b); }
                writer_str(ctx->writer, ",\"text\":"); writer_json(ctx->writer, buffer + pos, end - pos);
                writer_str(ctx->writer, "}"); ++ctx->count;
            }
            if (end < length) ++line_number;
            pos = end < length ? end + 1 : length;
        }
        free(buffer);
    }
    return !ctx->writer->failed && ctx->count < ctx->limit;
}

int wb_tools_dispatch(const WbWorkspace *workspace, WbProposalStore *proposals,
                      const char *tool_name, const char *arguments_json,
                      char *output, size_t output_capacity) {
    Field f[WB_TOOL_MAX_FIELDS]; size_t nf = 0;
    Writer w; int ok = 1;
    if (!workspace || !tool_name || !output || output_capacity < 32) return 0;
    memset(f, 0, sizeof(f)); output[0] = 0;
    w.p = output; w.n = 0; w.cap = output_capacity; w.failed = 0;
    if (!parse_args(arguments_json, f, &nf)) { result_error(&w, "Invalid JSON arguments."); goto done; }

    if (!strcmp(tool_name, "list_workspace_files")) {
        static const char *const allowed[] = {"directory", "recursive", "max_entries"};
        const char *directory = string_field(f, nf, "directory", 1);
        int recursive = bool_field(f, nf, "recursive", 0, &ok);
        long max = number_field(f, nf, "max_entries", 100, &ok);
        ListContext ctx;
        if (!ok || !fields_allowed(f, nf, allowed, 3) || !directory || is_internal_path(directory) || max < 1 || max > 200) result_error(&w, "Invalid list arguments.");
        else {
            ctx.workspace = workspace; ctx.writer = &w; ctx.limit = (size_t)max; ctx.count = 0; ctx.depth = 0; ctx.first = 1; ctx.recursive = recursive;
            result_ok(&w); writer_str(&w, "[");
            {
                int listed = wb_workspace_list(workspace, directory, (size_t)max, list_cb, &ctx);
                if (listed < 0) { w.n = 0; output[0] = 0; result_error(&w, "Directory is missing or outside the workspace."); }
                else writer_str(&w, "]");
            }
        }
    } else if (!strcmp(tool_name, "read_workspace_file")) {
        static const char *const allowed[] = {"path", "max_bytes"};
        const char *path = string_field(f, nf, "path", 1);
        long max = number_field(f, nf, "max_bytes", 32768, &ok);
        char *buffer;
        size_t length = 0;
        if (!ok || !fields_allowed(f, nf, allowed, 2) || !path || is_internal_path(path) || max < 1 || max > (long)WB_TOOL_READ_MAX) result_error(&w, "Invalid read arguments.");
        else {
            buffer = (char *)malloc((size_t)max + 1);
            if (!buffer) result_error(&w, "Out of memory.");
            else if (!wb_workspace_read_text(workspace, path, buffer, (size_t)max + 1, &length)) { free(buffer); result_error(&w, "File is missing, binary, or larger than the requested limit."); }
            else { result_ok(&w); writer_str(&w, "{\"path\":"); writer_json(&w, path, strlen(path)); writer_str(&w, ",\"content\":"); writer_json(&w, buffer, length); writer_str(&w, ",\"bytes\":"); { char b[24]; snprintf(b, sizeof(b), "%lu", (unsigned long)length); writer_str(&w, b); } writer_str(&w, "}"); free(buffer); }
        }
    } else if (!strcmp(tool_name, "search_workspace_text")) {
        static const char *const allowed[] = {"query", "directory", "max_matches", "extension"};
        const char *query = string_field(f, nf, "query", 1);
        const char *directory = string_field(f, nf, "directory", 0);
        const char *extension = string_field(f, nf, "extension", 0);
        long max = number_field(f, nf, "max_matches", 50, &ok);
        SearchContext ctx;
        if (!ok || !fields_allowed(f, nf, allowed, 4) || !query || !query[0] || strlen(query) > 512 || is_internal_path(directory) || max < 1 || max > 100) result_error(&w, "Invalid search arguments.");
        else {
            ctx.workspace = workspace; ctx.writer = &w; ctx.query = query; ctx.query_n = strlen(query); ctx.extension = extension; ctx.limit = (size_t)max; ctx.count = 0; ctx.visited = 0; ctx.depth = 0; ctx.first = 1;
            {
                size_t before = w.n;
                result_ok(&w); writer_str(&w, "[");
                if (wb_workspace_list(workspace, directory, 200, search_cb, &ctx) < 0) {
                    w.n = before; output[w.n] = 0; result_error(&w, "Directory is missing or outside the workspace.");
                } else writer_str(&w, "]");
            }
        }
    } else if (!strcmp(tool_name, "propose_create_file") || !strcmp(tool_name, "propose_update_file")) {
        static const char *const allowed[] = {"path", "content", "reason"};
        const char *path = string_field(f, nf, "path", 1);
        const Field *content = field(f, nf, "content");
        const char *reason = string_field(f, nf, "reason", 1);
        uint32_t id = 0;
        WbProposalResult r = WB_PROPOSAL_INVALID;
        if (!proposals || !fields_allowed(f, nf, allowed, 3) || !path || is_internal_path(path) || !content || content->type != 1 || !reason || !reason[0] || strlen(reason) > WB_PROPOSAL_REASON_MAX || content->length > WB_PROPOSAL_MAX_CONTENT)
            result_error(&w, "Invalid proposal arguments.");
        else if (!strcmp(tool_name, "propose_create_file"))
            r = wb_proposals_stage_create(proposals, workspace, path, content->value, content->length, reason, &id);
        else
            r = wb_proposals_stage_update(proposals, workspace, path, content->value, content->length, reason, &id);
        if (w.n == 0) {
            if (r == WB_PROPOSAL_OK) { result_ok(&w); writer_str(&w, "{\"proposal_id\":"); { char b[24]; snprintf(b, sizeof(b), "%lu", (unsigned long)id); writer_str(&w, b); } writer_str(&w, ",\"status\":\"awaiting_review\"}"); }
            else result_error(&w, r == WB_PROPOSAL_FULL ? "Proposal queue is full." : "Could not stage proposal; check path, file type, and workspace permissions.");
        }
    } else {
        result_error(&w, "Tool is not allowlisted.");
    }

done:
    {
        size_t i; for (i = 0; i < nf; ++i) free(f[i].value);
    }
    if (w.failed) { output[0] = 0; return 0; }
    return 1;
}
