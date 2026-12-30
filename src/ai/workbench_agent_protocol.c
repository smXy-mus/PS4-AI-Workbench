#include "workbench_agent_protocol.h"
#include "workbench_tools.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { const char *p; size_t n, pos; } Json;
typedef struct { size_t start, end; char type; } Value;

static void ws(Json *j) {
    while (j->pos < j->n && (j->p[j->pos] == ' ' || j->p[j->pos] == '\n' ||
           j->p[j->pos] == '\r' || j->p[j->pos] == '\t')) ++j->pos;
}

static int hex4(Json *j, unsigned *out) {
    unsigned v = 0;
    for (int i = 0; i < 4; ++i) {
        unsigned char c;
        int d;
        if (j->pos >= j->n) return 0;
        c = (unsigned char)j->p[j->pos++];
        if (c >= '0' && c <= '9') d = c - '0';
        else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
        else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
        else return 0;
        v = (v << 4) | (unsigned)d;
    }
    *out = v;
    return 1;
}

static int utf8(char *out, size_t cap, size_t *used, unsigned cp) {
    unsigned char b[4]; size_t n;
    if (!cp) return 0;
    if (cp <= 0x7f) b[0] = (unsigned char)cp, n = 1;
    else if (cp <= 0x7ff) b[0] = 0xc0 | (cp >> 6), b[1] = 0x80 | (cp & 63), n = 2;
    else if (cp <= 0xffff) b[0] = 0xe0 | (cp >> 12), b[1] = 0x80 | ((cp >> 6) & 63), b[2] = 0x80 | (cp & 63), n = 3;
    else if (cp <= 0x10ffff) b[0] = 0xf0 | (cp >> 18), b[1] = 0x80 | ((cp >> 12) & 63), b[2] = 0x80 | ((cp >> 6) & 63), b[3] = 0x80 | (cp & 63), n = 4;
    else return 0;
    if (*used + n >= cap) return 0;
    memcpy(out + *used, b, n); *used += n;
    return 1;
}

static int string(Json *j, char *out, size_t cap, size_t *length) {
    size_t used = 0;
    if (j->pos >= j->n || j->p[j->pos++] != '"') return 0;
    while (j->pos < j->n) {
        unsigned char c = (unsigned char)j->p[j->pos++];
        if (c == '"') {
            if (out) out[used] = 0;
            if (length) *length = used;
            return 1;
        }
        if (c < 0x20) return 0;
        if (c != '\\') {
            if (out) { if (used + 1 >= cap) return 0; out[used] = (char)c; }
            ++used;
            continue;
        }
        if (j->pos >= j->n) return 0;
        c = (unsigned char)j->p[j->pos++];
        if (c == '"' || c == '\\' || c == '/') {
            if (out) { if (used + 1 >= cap) return 0; out[used] = (char)c; }
            ++used;
        } else if (c == 'n' || c == 'r' || c == 't' || c == 'b' || c == 'f') {
            char v = c == 'n' ? '\n' : c == 'r' ? '\r' : c == 't' ? '\t' : c == 'b' ? '\b' : '\f';
            if (out) { if (used + 1 >= cap) return 0; out[used] = v; }
            ++used;
        } else if (c == 'u') {
            unsigned cp, lo;
            if (!hex4(j, &cp)) return 0;
            if (cp >= 0xd800 && cp <= 0xdbff) {
                if (j->n - j->pos < 2 || j->p[j->pos++] != '\\' || j->p[j->pos++] != 'u' ||
                    !hex4(j, &lo) || lo < 0xdc00 || lo > 0xdfff) return 0;
                cp = 0x10000 + ((cp - 0xd800) << 10) + (lo - 0xdc00);
            } else if (cp >= 0xdc00 && cp <= 0xdfff) return 0;
            if (out) { if (!utf8(out, cap, &used, cp)) return 0; }
            else {
                char tmp[5]; size_t z = 0;
                if (!utf8(tmp, sizeof(tmp), &z, cp)) return 0;
                used += z;
            }
        } else return 0;
    }
    return 0;
}

static int value(Json *j, Value *v, int depth) {
    if (depth > 32) return 0;
    ws(j);
    if (j->pos >= j->n) return 0;
    v->start = j->pos;
    if (j->p[j->pos] == '"') {
        v->type = 's';
        if (!string(j, NULL, 0, NULL)) return 0;
    } else if (j->p[j->pos] == '{') {
        v->type = 'o'; ++j->pos; ws(j);
        if (j->pos < j->n && j->p[j->pos] == '}') ++j->pos;
        else for (;;) {
            size_t key_n;
            if (!string(j, NULL, 0, &key_n)) return 0;
            ws(j); if (j->pos >= j->n || j->p[j->pos++] != ':') return 0;
            Value child; if (!value(j, &child, depth + 1)) return 0;
            ws(j); if (j->pos >= j->n) return 0;
            if (j->p[j->pos] == '}') { ++j->pos; break; }
            if (j->p[j->pos++] != ',') return 0;
            ws(j);
        }
    } else if (j->p[j->pos] == '[') {
        v->type = 'a'; ++j->pos; ws(j);
        if (j->pos < j->n && j->p[j->pos] == ']') ++j->pos;
        else for (;;) {
            Value child; if (!value(j, &child, depth + 1)) return 0;
            ws(j); if (j->pos >= j->n) return 0;
            if (j->p[j->pos] == ']') { ++j->pos; break; }
            if (j->p[j->pos++] != ',') return 0;
            ws(j);
        }
    } else {
        /* JSON primitives must be exact literals or a valid JSON number.
         * The previous delimiter scan accepted tokens such as "tru" and
         * "01", allowing malformed tool arguments/catalogs through validation. */
        v->type = 'p';
        if (j->n - j->pos >= 4 && !memcmp(j->p + j->pos, "true", 4)) {
            j->pos += 4;
        } else if (j->n - j->pos >= 5 && !memcmp(j->p + j->pos, "false", 5)) {
            j->pos += 5;
        } else if (j->n - j->pos >= 4 && !memcmp(j->p + j->pos, "null", 4)) {
            j->pos += 4;
        } else {
            size_t p = j->pos;
            if (j->p[p] == '-') ++p;
            if (p >= j->n) return 0;
            if (j->p[p] == '0') {
                ++p;
                if (p < j->n && j->p[p] >= '0' && j->p[p] <= '9') return 0;
            } else {
                if (j->p[p] < '1' || j->p[p] > '9') return 0;
                while (p < j->n && j->p[p] >= '0' && j->p[p] <= '9') ++p;
            }
            if (p < j->n && j->p[p] == '.') {
                ++p;
                if (p >= j->n || j->p[p] < '0' || j->p[p] > '9') return 0;
                while (p < j->n && j->p[p] >= '0' && j->p[p] <= '9') ++p;
            }
            if (p < j->n && (j->p[p] == 'e' || j->p[p] == 'E')) {
                ++p;
                if (p < j->n && (j->p[p] == '+' || j->p[p] == '-')) ++p;
                if (p >= j->n || j->p[p] < '0' || j->p[p] > '9') return 0;
                while (p < j->n && j->p[p] >= '0' && j->p[p] <= '9') ++p;
            }
            j->pos = p;
        }
    }
    v->end = j->pos;
    return 1;
}

static int object_get(Json *j, Value object, const char *key, Value *out) {
    Json q = *j;
    size_t wanted = strlen(key);
    if (object.type != 'o') return 0;
    q.pos = object.start + 1;
    while (q.pos < object.end) {
        char name[128]; size_t n;
        ws(&q);
        if (q.pos < object.end && q.p[q.pos] == '}') break;
        if (!string(&q, name, sizeof(name), &n)) return 0;
        ws(&q); if (q.pos >= object.end || q.p[q.pos++] != ':') return 0;
        Value v; if (!value(&q, &v, 0)) return 0;
        if (n == wanted && !memcmp(name, key, n)) { *out = v; return 1; }
        ws(&q);
        if (q.pos < object.end && q.p[q.pos] == ',') ++q.pos;
        else break;
    }
    return 0;
}

static int array_empty(Json *j, Value array) {
    Json q = *j;
    if (array.type != 'a') return 0;
    q.pos = array.start + 1; ws(&q);
    return q.pos < array.end && q.p[q.pos] == ']';
}

static int array_has_second(Json *j, Value array) {
    Json q = *j; Value first;
    if (array.type != 'a') return 0;
    q.pos = array.start + 1;
    if (!value(&q, &first, 0)) return 0;
    ws(&q);
    return q.pos < array.end && q.p[q.pos] == ',';
}

static int array_first(Json *j, Value array, Value *out) {
    Json q = *j;
    if (array.type != 'a') return 0;
    q.pos = array.start + 1; ws(&q);
    if (q.pos >= array.end || q.p[q.pos] == ']') return 0;
    return value(&q, out, 0);
}

static int copy_string(Json *j, Value v, char *out, size_t cap, int allow_empty) {
    Json q = *j; size_t n = 0;
    if (v.type != 's') return 0;
    q.pos = v.start;
    if (!string(&q, out, cap, &n) || (!allow_empty && n == 0)) return 0;
    return 1;
}

static int append_char(char *out, size_t cap, size_t *n, char c) {
    if (*n + 1 >= cap) return 0;
    out[(*n)++] = c; out[*n] = 0; return 1;
}

static int append_json_string(char *out, size_t cap, size_t *n, const char *s) {
    if (!append_char(out, cap, n, '"')) return 0;
    for (; *s; ++s) {
        unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\') {
            if (!append_char(out, cap, n, '\\') || !append_char(out, cap, n, (char)c)) return 0;
        } else if (c == '\n' || c == '\r' || c == '\t') {
            if (!append_char(out, cap, n, '\\') ||
                !append_char(out, cap, n, c == '\n' ? 'n' : c == '\r' ? 'r' : 't')) return 0;
        } else if (c < 0x20) {
            char b[7]; int k = snprintf(b, sizeof(b), "\\u%04x", c);
            if (k != 6 || cap - *n <= 6) return 0;
            memcpy(out + *n, b, 6); *n += 6; out[*n] = 0;
        } else if (!append_char(out, cap, n, (char)c)) return 0;
    }
    return append_char(out, cap, n, '"');
}

static int raw_value(char *out, size_t cap, size_t *n, const char *json, Value v) {
    size_t len = v.end - v.start;
    if (len >= cap - *n) return 0;
    memcpy(out + *n, json + v.start, len); *n += len; out[*n] = 0;
    return 1;
}

int wb_agent_parse_completion(const char *json, size_t length, WbAgentReply *reply) {
    Json j; Value root, choices, choice, message, content, calls, call, fn, id, name, args;
    if (!json || !reply || !length || length > WB_AGENT_RESPONSE_MAX) return 0;
    memset(reply, 0, sizeof(*reply));
    memset(&content, 0, sizeof(content));
    j.p = json; j.n = length; j.pos = 0;
    if (!value(&j, &root, 0) || root.type != 'o') return 0;
    ws(&j); if (j.pos != j.n || !object_get(&j, root, "choices", &choices) ||
        !array_first(&j, choices, &choice) || choice.type != 'o' ||
        !object_get(&j, choice, "message", &message) || message.type != 'o') return 0;
    if (!object_get(&j, message, "content", &content)) return 0;
    if (content.type == 's') {
        if (!copy_string(&j, content, reply->content, sizeof(reply->content), 1)) return 0;
    } else if (content.type != 'p' || content.end - content.start != 4 || memcmp(json + content.start, "null", 4)) return 0;
    if (!object_get(&j, message, "tool_calls", &calls)) return 1;
    if (calls.type != 'a') return 0;
    if (array_empty(&j, calls)) return 1;
    if (array_has_second(&j, calls) || !array_first(&j, calls, &call) || call.type != 'o') return 0;
    if (!object_get(&j, call, "id", &id) || !copy_string(&j, id, reply->calls[0].id, sizeof(reply->calls[0].id), 0) ||
        !object_get(&j, call, "function", &fn) || fn.type != 'o' ||
        !object_get(&j, fn, "name", &name) || !copy_string(&j, name, reply->calls[0].name, sizeof(reply->calls[0].name), 0) ||
        !object_get(&j, fn, "arguments", &args)) return 0;
    if (args.type == 's') {
        if (!copy_string(&j, args, reply->calls[0].arguments, sizeof(reply->calls[0].arguments), 1)) return 0;
    } else if (args.type == 'o') {
        size_t n = args.end - args.start;
        if (n >= sizeof(reply->calls[0].arguments)) return 0;
        memcpy(reply->calls[0].arguments, json + args.start, n);
        reply->calls[0].arguments[n] = 0;
    } else return 0;
    reply->call_count = 1;
    reply->has_tool_calls = 1;
    return 1;
}


int wb_agent_parse_local_reply(const char *json, size_t length, WbAgentReply *reply) {
    Json j;
    Value root, answer, tool_call, name, arguments;
    static unsigned local_tool_serial;
    if (!json || !reply || !length || length > WB_AGENT_RESPONSE_MAX) return 0;
    memset(reply, 0, sizeof(*reply));
    j.p = json; j.n = length; j.pos = 0;
    if (!value(&j, &root, 0) || root.type != 'o') return 0;
    ws(&j);
    if (j.pos != j.n) return 0;
    if (object_get(&j, root, "answer", &answer)) {
        if (!copy_string(&j, answer, reply->content, sizeof(reply->content), 1)) return 0;
        return !object_get(&j, root, "tool_call", &tool_call);
    }
    if (!object_get(&j, root, "tool_call", &tool_call) || tool_call.type != 'o' ||
        !object_get(&j, tool_call, "name", &name) ||
        !copy_string(&j, name, reply->calls[0].name,
                     sizeof(reply->calls[0].name), 0) ||
        !object_get(&j, tool_call, "arguments", &arguments) ||
        arguments.type != 'o') return 0;
    {
        size_t n = arguments.end - arguments.start;
        if (n >= sizeof(reply->calls[0].arguments)) return 0;
        memcpy(reply->calls[0].arguments, json + arguments.start, n);
        reply->calls[0].arguments[n] = 0;
    }
    if (++local_tool_serial == 0) ++local_tool_serial;
    snprintf(reply->calls[0].id, sizeof(reply->calls[0].id),
             "gguf_local_%u", local_tool_serial);
    reply->call_count = 1;
    reply->has_tool_calls = 1;
    return 1;
}

int wb_agent_wrap_local_reply(const char *json, size_t length,
                              char *completion_json, size_t capacity) {
    WbAgentReply reply;
    size_t n = 0;
    char message[WB_AGENT_ARGUMENTS_MAX + 512];
    if (!completion_json || !capacity ||
        !wb_agent_parse_local_reply(json, length, &reply)) return 0;
    completion_json[0] = 0;
    if (!append_char(completion_json, capacity, &n, '{') ||
        !append_json_string(completion_json, capacity, &n, "choices") ||
        !append_char(completion_json, capacity, &n, ':') ||
        !append_char(completion_json, capacity, &n, '[') ||
        !append_char(completion_json, capacity, &n, '{') ||
        !append_json_string(completion_json, capacity, &n, "message") ||
        !append_char(completion_json, capacity, &n, ':')) return 0;
    if (reply.has_tool_calls) {
        if (!wb_agent_format_assistant_calls(&reply, message, sizeof(message)) ||
            strlen(message) >= capacity - n) return 0;
        memcpy(completion_json + n, message, strlen(message));
        n += strlen(message); completion_json[n] = 0;
    } else {
        if (!append_char(completion_json, capacity, &n, '{') ||
            !append_json_string(completion_json, capacity, &n, "content") ||
            !append_char(completion_json, capacity, &n, ':') ||
            !append_json_string(completion_json, capacity, &n, reply.content) ||
            !append_char(completion_json, capacity, &n, ',') ||
            !append_json_string(completion_json, capacity, &n, "tool_calls") ||
            !append_char(completion_json, capacity, &n, ':') ||
            !append_char(completion_json, capacity, &n, '[') ||
            !append_char(completion_json, capacity, &n, ']') ||
            !append_char(completion_json, capacity, &n, '}')) return 0;
    }
    return append_char(completion_json, capacity, &n, '}') &&
           append_char(completion_json, capacity, &n, ']') &&
           append_char(completion_json, capacity, &n, '}');
}

int wb_agent_format_assistant_calls(const WbAgentReply *reply, char *out, size_t capacity) {
    size_t n = 0;
    if (!reply || !out || !capacity || !reply->has_tool_calls || reply->call_count != 1) return 0;
    out[0] = 0;
    if (!append_char(out, capacity, &n, '{') ||
        !append_json_string(out, capacity, &n, "role") || !append_char(out, capacity, &n, ':') ||
        !append_json_string(out, capacity, &n, "assistant") ||
        !append_char(out, capacity, &n, ',') || !append_json_string(out, capacity, &n, "content") ||
        !append_char(out, capacity, &n, ':') || !append_char(out, capacity, &n, 'n') ||
        !append_char(out, capacity, &n, 'u') || !append_char(out, capacity, &n, 'l') ||
        !append_char(out, capacity, &n, 'l') || !append_char(out, capacity, &n, ',') ||
        !append_json_string(out, capacity, &n, "tool_calls") || !append_char(out, capacity, &n, ':') ||
        !append_char(out, capacity, &n, '[') || !append_char(out, capacity, &n, '{') ||
        !append_json_string(out, capacity, &n, "id") || !append_char(out, capacity, &n, ':') ||
        !append_json_string(out, capacity, &n, reply->calls[0].id) ||
        !append_char(out, capacity, &n, ',') || !append_json_string(out, capacity, &n, "type") ||
        !append_char(out, capacity, &n, ':') || !append_json_string(out, capacity, &n, "function") ||
        !append_char(out, capacity, &n, ',') || !append_json_string(out, capacity, &n, "function") ||
        !append_char(out, capacity, &n, ':') || !append_char(out, capacity, &n, '{') ||
        !append_json_string(out, capacity, &n, "name") || !append_char(out, capacity, &n, ':') ||
        !append_json_string(out, capacity, &n, reply->calls[0].name) ||
        !append_char(out, capacity, &n, ',') || !append_json_string(out, capacity, &n, "arguments") ||
        !append_char(out, capacity, &n, ':') ||
        !append_json_string(out, capacity, &n, reply->calls[0].arguments) ||
        !append_char(out, capacity, &n, '}') || !append_char(out, capacity, &n, '}') ||
        !append_char(out, capacity, &n, ']') || !append_char(out, capacity, &n, '}')) return 0;
    return 1;
}

int wb_agent_format_tool_result(const char *tool_call_id, const char *result_json,
                                char *out, size_t capacity) {
    size_t n = 0;
    if (!tool_call_id || !tool_call_id[0] || !result_json || !out || !capacity) return 0;
    out[0] = 0;
    return append_char(out, capacity, &n, '{') &&
           append_json_string(out, capacity, &n, "role") && append_char(out, capacity, &n, ':') &&
           append_json_string(out, capacity, &n, "tool") &&
           append_char(out, capacity, &n, ',') && append_json_string(out, capacity, &n, "tool_call_id") &&
           append_char(out, capacity, &n, ':') && append_json_string(out, capacity, &n, tool_call_id) &&
           append_char(out, capacity, &n, ',') && append_json_string(out, capacity, &n, "content") &&
           append_char(out, capacity, &n, ':') && append_json_string(out, capacity, &n, result_json) &&
           append_char(out, capacity, &n, '}');
}




int wb_agent_extract_tools(const char *catalog_json, char *out, size_t capacity) {
    Json j; Value root, tools;
    size_t n;
    if (!catalog_json || !out || !capacity) return 0;
    j.p = catalog_json; j.n = strlen(catalog_json); j.pos = 0;
    if (!value(&j, &root, 0) || root.type != 'o') return 0;
    ws(&j);
    if (j.pos != j.n || !object_get(&j, root, "tools", &tools) || tools.type != 'a') return 0;
    n = tools.end - tools.start;
    if (n >= capacity) return 0;
    memcpy(out, catalog_json + tools.start, n);
    out[n] = 0;
    return 1;
}

static int validate_json_type(const char *json, char expected) {
    Json j; Value v;
    if (!json) return 0;
    j.p = json; j.n = strlen(json); j.pos = 0;
    if (!j.n || j.n > WB_AGENT_RESPONSE_MAX || !value(&j, &v, 0)) return 0;
    ws(&j);
    return j.pos == j.n && v.type == expected;
}

int wb_agent_format_initial_messages(const char *system_prompt, const char *user_task,
                                      char *out, size_t capacity) {
    size_t n = 0;
    if (!system_prompt || !user_task || !out || !capacity) return 0;
    out[0] = 0;
    return append_char(out, capacity, &n, '[') &&
           append_char(out, capacity, &n, '{') &&
           append_json_string(out, capacity, &n, "role") && append_char(out, capacity, &n, ':') &&
           append_json_string(out, capacity, &n, "system") && append_char(out, capacity, &n, ',') &&
           append_json_string(out, capacity, &n, "content") && append_char(out, capacity, &n, ':') &&
           append_json_string(out, capacity, &n, system_prompt) && append_char(out, capacity, &n, '}') &&
           append_char(out, capacity, &n, ',') && append_char(out, capacity, &n, '{') &&
           append_json_string(out, capacity, &n, "role") && append_char(out, capacity, &n, ':') &&
           append_json_string(out, capacity, &n, "user") && append_char(out, capacity, &n, ',') &&
           append_json_string(out, capacity, &n, "content") && append_char(out, capacity, &n, ':') &&
           append_json_string(out, capacity, &n, user_task) && append_char(out, capacity, &n, '}') &&
           append_char(out, capacity, &n, ']');
}

int wb_agent_append_message(const char *messages_json, const char *message_json,
                            char *out, size_t capacity) {
    size_t n;
    Json array_parser, message_parser; Value array, message;
    int empty;
    if (!messages_json || !message_json || !out || !capacity ||
        !validate_json_type(messages_json, 'a') || !validate_json_type(message_json, 'o')) return 0;
    n = strlen(messages_json);
    while (n && (messages_json[n - 1] == ' ' || messages_json[n - 1] == '\n' ||
                 messages_json[n - 1] == '\r' || messages_json[n - 1] == '\t')) --n;
    if (n < 2 || messages_json[n - 1] != ']') return 0;
    if (n + strlen(message_json) + 2 >= capacity) return 0;
    array_parser.p = messages_json; array_parser.n = n; array_parser.pos = 0;
    if (!value(&array_parser, &array, 0) || array.type != 'a') return 0;
    empty = array_empty(&array_parser, array);
    message_parser.p = message_json; message_parser.n = strlen(message_json); message_parser.pos = 0;
    if (!value(&message_parser, &message, 0) || message.type != 'o') return 0;
    memcpy(out, messages_json, n - 1);
    out[n - 1] = 0;
    if (!empty) out[n - 1] = ',';
    else out[n - 1] = 0;
    strcat(out, message_json);
    strcat(out, "]");
    return 1;
}

int wb_agent_build_request(const char *model, const char *messages_json,
                           const char *tools_json, int max_tokens,
                           char *out, size_t capacity) {
    size_t n = 0;
    if (!model || !model[0] || !messages_json || !tools_json || !out || !capacity ||
        max_tokens < 1 || max_tokens > 8192 ||
        !validate_json_type(messages_json, 'a') || !validate_json_type(tools_json, 'a')) return 0;
    out[0] = 0;
    if (!append_char(out, capacity, &n, '{') ||
        !append_json_string(out, capacity, &n, "model") || !append_char(out, capacity, &n, ':') ||
        !append_json_string(out, capacity, &n, model) || !append_char(out, capacity, &n, ',') ||
        !append_json_string(out, capacity, &n, "messages") || !append_char(out, capacity, &n, ':')) return 0;
    if (strlen(messages_json) >= capacity - n) return 0;
    memcpy(out + n, messages_json, strlen(messages_json)); n += strlen(messages_json); out[n] = 0;
    if (!append_char(out, capacity, &n, ',') ||
        !append_json_string(out, capacity, &n, "tools") || !append_char(out, capacity, &n, ':')) return 0;
    if (strlen(tools_json) >= capacity - n) return 0;
    memcpy(out + n, tools_json, strlen(tools_json)); n += strlen(tools_json); out[n] = 0;
    if (!append_char(out, capacity, &n, ',') ||
        !append_json_string(out, capacity, &n, "tool_choice") || !append_char(out, capacity, &n, ':') ||
        !append_json_string(out, capacity, &n, "auto") ||
        !append_char(out, capacity, &n, ',') ||
        !append_json_string(out, capacity, &n, "parallel_tool_calls") || !append_char(out, capacity, &n, ':') ||
        !append_char(out, capacity, &n, 'f') || !append_char(out, capacity, &n, 'a') ||
        !append_char(out, capacity, &n, 'l') || !append_char(out, capacity, &n, 's') ||
        !append_char(out, capacity, &n, 'e') ||
        !append_char(out, capacity, &n, ',') ||
        !append_json_string(out, capacity, &n, "stream") || !append_char(out, capacity, &n, ':') ||
        !append_char(out, capacity, &n, 'f') || !append_char(out, capacity, &n, 'a') ||
        !append_char(out, capacity, &n, 'l') || !append_char(out, capacity, &n, 's') ||
        !append_char(out, capacity, &n, 'e') ||
        !append_char(out, capacity, &n, ',') ||
        !append_json_string(out, capacity, &n, "max_tokens") || !append_char(out, capacity, &n, ':')) return 0;
    {
        char number[16]; int k = snprintf(number, sizeof(number), "%d", max_tokens);
        if (k <= 0 || (size_t)k >= sizeof(number) || (size_t)k >= capacity - n) return 0;
        memcpy(out + n, number, (size_t)k); n += (size_t)k; out[n] = 0;
    }
    return append_char(out, capacity, &n, '}');
}

int wb_agent_execute_reply(const WbWorkspace *workspace, WbProposalStore *proposals,
                           const WbAgentReply *reply,
                           char *assistant_message, size_t assistant_capacity,
                           char *tool_message, size_t tool_capacity) {
    static const char oom_result[] = "{\"ok\":false,\"error\":\"Insufficient memory for tool output.\"}";
    char *result;
    if (!workspace || !proposals || !reply || !reply->has_tool_calls ||
        reply->call_count != 1 || !assistant_message || !tool_message) return 0;
    if (!wb_agent_format_assistant_calls(reply, assistant_message, assistant_capacity)) return 0;
    result = (char *)malloc(WB_AGENT_CONTENT_MAX);
    if (!result) {
        if (!wb_agent_format_tool_result(reply->calls[0].id, oom_result, tool_message, tool_capacity)) {
            assistant_message[0] = 0;
            return 0;
        }
        return 1;
    }
    if (!wb_tools_dispatch(workspace, proposals, reply->calls[0].name,
                           reply->calls[0].arguments, result, WB_AGENT_CONTENT_MAX))
        strcpy(result, "{\"ok\":false,\"error\":\"Tool result exceeded its output limit.\"}");
    if (!wb_agent_format_tool_result(reply->calls[0].id, result, tool_message, tool_capacity)) {
        free(result);
        assistant_message[0] = 0;
        return 0;
    }
    free(result);
    return 1;
}


int wb_agent_parse_messages(const char *json, WbAgentChatMessage *messages,
                            size_t capacity, size_t *message_count) {
    Json root_parser, items;
    Value root, item, role, content;
    size_t count = 0;
    if (!json || !messages || !capacity || !message_count) return 0;
    *message_count = 0;
    root_parser.p = json;
    root_parser.n = strlen(json);
    root_parser.pos = 0;
    if (!root_parser.n || root_parser.n > WB_AGENT_RESPONSE_MAX ||
        !value(&root_parser, &root, 0) || root.type != 'a') return 0;
    ws(&root_parser);
    if (root_parser.pos != root_parser.n) return 0;
    items = root_parser;
    items.pos = root.start + 1;
    ws(&items);
    while (items.pos < root.end && items.p[items.pos] != ']') {
        char role_text[16];
        if (count >= capacity || count >= WB_AGENT_CHAT_MESSAGE_MAX ||
            !value(&items, &item, 0) || item.type != 'o' ||
            !object_get(&items, item, "role", &role) ||
            !copy_string(&items, role, role_text, sizeof(role_text), 0) ||
            !object_get(&items, item, "content", &content)) return 0;
        if (content.type == 's') {
            if (!copy_string(&items, content, messages[count].content,
                             sizeof(messages[count].content), 1)) return 0;
        } else if (!strcmp(role_text, "assistant") && content.type == 'p' &&
                   content.end - content.start == 4 &&
                   !memcmp(items.p + content.start, "null", 4)) {
            Value calls, call, fn, name;
            char tool_name[WB_AGENT_TOOL_NAME_MAX];
            /* llama's chat ABI has no tool_calls field, so preserve the tool
             * name as assistant text and let the following tool result carry data. */
            if (!object_get(&items, item, "tool_calls", &calls) || calls.type != 'a' ||
                array_empty(&items, calls) || array_has_second(&items, calls) ||
                !array_first(&items, calls, &call) || call.type != 'o' ||
                !object_get(&items, call, "function", &fn) || fn.type != 'o' ||
                !object_get(&items, fn, "name", &name) ||
                !copy_string(&items, name, tool_name, sizeof(tool_name), 0)) return 0;
            {
                int written = snprintf(messages[count].content, sizeof(messages[count].content),
                                       "[assistant requested workspace tool: %s]", tool_name);
                if (written < 0 || (size_t)written >= sizeof(messages[count].content)) return 0;
            }
        } else return 0;
        if (strcmp(role_text, "system") && strcmp(role_text, "user") &&
            strcmp(role_text, "assistant") && strcmp(role_text, "tool")) return 0;
        memcpy(messages[count].role, role_text, strlen(role_text) + 1);
        ++count;
        ws(&items);
        if (items.pos >= root.end) return 0;
        if (items.p[items.pos] == ',') {
            ++items.pos;
            ws(&items);
        } else if (items.p[items.pos] == ']') {
            break;
        } else return 0;
    }
    if (!count || items.pos >= root.end || items.p[items.pos] != ']') return 0;
    *message_count = count;
    return 1;
}


int wb_agent_parse_request(const char *request_json,
                           char *messages_json, size_t messages_capacity,
                           char *tools_json, size_t tools_capacity,
                           unsigned *max_tokens) {
    Json j;
    Value root, messages, tools, tokens;
    char number[16];
    char *end = NULL;
    unsigned long parsed_tokens;
    size_t number_length;
    if (!request_json || !messages_json || !messages_capacity ||
        !tools_json || !tools_capacity || !max_tokens) return 0;
    messages_json[0] = 0;
    tools_json[0] = 0;
    j.p = request_json; j.n = strlen(request_json); j.pos = 0;
    if (!j.n || j.n > WB_AGENT_RESPONSE_MAX ||
        !value(&j, &root, 0) || root.type != 'o') return 0;
    ws(&j);
    if (j.pos != j.n ||
        !object_get(&j, root, "messages", &messages) || messages.type != 'a' ||
        !object_get(&j, root, "tools", &tools) || tools.type != 'a' ||
        !object_get(&j, root, "max_tokens", &tokens) || tokens.type != 'p')
        return 0;
    {
        size_t offset = 0;
        if (!raw_value(messages_json, messages_capacity, &offset, request_json, messages)) return 0;
        offset = 0;
        if (!raw_value(tools_json, tools_capacity, &offset, request_json, tools)) return 0;
    }
    if (!validate_json_type(messages_json, 'a') || !validate_json_type(tools_json, 'a')) return 0;
    number_length = tokens.end - tokens.start;
    if (!number_length || number_length >= sizeof(number)) return 0;
    memcpy(number, request_json + tokens.start, number_length);
    number[number_length] = 0;
    if (number[0] == '-' || number[0] == '0' && number[1]) return 0;
    parsed_tokens = strtoul(number, &end, 10);
    if (!end || *end || parsed_tokens < 1 || parsed_tokens > 1024) return 0;
    *max_tokens = (unsigned)parsed_tokens;
    return 1;
}
