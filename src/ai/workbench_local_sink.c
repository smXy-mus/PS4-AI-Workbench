#include "workbench_local_sink.h"

#include <string.h>

int wb_local_sink_begin(WbLocalSink *sink, char *buffer, size_t capacity) {
    if (!sink || !buffer || !capacity || sink->active) return 0;
    sink->buffer = buffer;
    sink->capacity = capacity;
    sink->length = 0;
    sink->overflow = 0;
    sink->active = 1;
    buffer[0] = '\0';
    return 1;
}

int wb_local_sink_write(WbLocalSink *sink, const char *data, size_t length) {
    if (!sink || !sink->active || (!data && length)) return 0;
    if (sink->length >= sink->capacity ||
        length > sink->capacity - sink->length - 1) {
        sink->overflow = 1;
        return 0;
    }
    if (length) memcpy(sink->buffer + sink->length, data, length);
    sink->length += length;
    sink->buffer[sink->length] = '\0';
    return 1;
}

int wb_local_sink_finish(WbLocalSink *sink, size_t *written) {
    int ok;
    if (!sink || !sink->active) {
        if (written) *written = 0;
        return 0;
    }
    ok = !sink->overflow;
    if (written) *written = sink->length;
    if (sink->buffer && sink->capacity) sink->buffer[sink->length] = '\0';
    sink->active = 0;
    sink->buffer = NULL;
    sink->capacity = sink->length = 0;
    sink->overflow = 0;
    return ok;
}

int wb_local_sink_strip_http_headers(char *buffer, size_t capacity, size_t *length) {
    size_t i, body_length;
    if (!buffer || !length || !capacity || *length >= capacity) return 0;
    if (buffer[*length] != '\0') return 0;
    for (i = 0; i + 3 < *length; ++i) {
        if (buffer[i] == '\r' && buffer[i + 1] == '\n' &&
            buffer[i + 2] == '\r' && buffer[i + 3] == '\n') break;
    }
    if (i + 3 >= *length) return 0;
    body_length = *length - (i + 4);
    memmove(buffer, buffer + i + 4, body_length);
    buffer[body_length] = '\0';
    *length = body_length;
    return 1;
}
