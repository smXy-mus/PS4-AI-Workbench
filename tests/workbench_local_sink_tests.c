#include "workbench_local_sink.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    WbLocalSink sink = {0};
    char buffer[8];
    size_t written = 99;

    assert(wb_local_sink_begin(&sink, buffer, sizeof(buffer)));
    assert(!strcmp(buffer, ""));
    assert(!wb_local_sink_begin(&sink, buffer, sizeof(buffer)));
    assert(wb_local_sink_write(&sink, "abc", 3));
    assert(wb_local_sink_write(&sink, "de", 2));
    assert(!strcmp(buffer, "abcde"));
    assert(wb_local_sink_finish(&sink, &written));
    assert(written == 5 && !strcmp(buffer, "abcde"));
    assert(!wb_local_sink_write(&sink, "x", 1));
    assert(!wb_local_sink_finish(&sink, &written) && written == 0);

    /* A failed append is atomic: previously captured bytes remain intact. */
    assert(wb_local_sink_begin(&sink, buffer, sizeof(buffer)));
    assert(wb_local_sink_write(&sink, "abc", 3));
    assert(!wb_local_sink_write(&sink, "defgh", 5));
    assert(!strcmp(buffer, "abc"));
    assert(!wb_local_sink_finish(&sink, &written));
    assert(written == 3 && !strcmp(buffer, "abc"));

    /* Capacity includes the NUL byte; exact payload fit is accepted. */
    assert(wb_local_sink_begin(&sink, buffer, 6));
    assert(wb_local_sink_write(&sink, "12345", 5));
    assert(wb_local_sink_finish(&sink, &written));
    assert(written == 5 && !strcmp(buffer, "12345"));

    /* Bounded HTTP framing removal is in-place and keeps the result terminated. */
    {
        char response[64] = "HTTP/1.1 200 OK\r\nContent-Length: 8\r\n\r\n{\"ok\":1}";
        size_t length = strlen(response);
        assert(wb_local_sink_strip_http_headers(response, sizeof(response), &length));
        assert(length == 8 && !strcmp(response, "{\"ok\":1}"));
    }
    {
        char malformed[16] = "not-http";
        size_t length = strlen(malformed);
        assert(!wb_local_sink_strip_http_headers(malformed, sizeof(malformed), &length));
        assert(length == 8 && !strcmp(malformed, "not-http"));
        assert(!wb_local_sink_strip_http_headers(malformed, 8, &length));
    }

    assert(!wb_local_sink_begin(&sink, buffer, 0));
    puts("local sink tests passed");
    return 0;
}
