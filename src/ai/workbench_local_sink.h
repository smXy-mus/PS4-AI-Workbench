#ifndef WORKBENCH_LOCAL_SINK_H
#define WORKBENCH_LOCAL_SINK_H

#include <stddef.h>

typedef struct {
    char *buffer;
    size_t capacity;
    size_t length;
    int active;
    int overflow;
} WbLocalSink;

/* Begin a bounded NUL-terminated byte sink. The caller owns the buffer. */
int wb_local_sink_begin(WbLocalSink *sink, char *buffer, size_t capacity);
/* Append all bytes or fail without a partial append. One byte is reserved for NUL. */
int wb_local_sink_write(WbLocalSink *sink, const char *data, size_t length);
/* Finish the sink and return its byte count. Returns 0 after any overflow. */
int wb_local_sink_finish(WbLocalSink *sink, size_t *written);
/* Strip a bounded HTTP response header in place; preserve NUL termination. */
int wb_local_sink_strip_http_headers(char *buffer, size_t capacity, size_t *length);

#endif
