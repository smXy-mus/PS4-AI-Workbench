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

    assert(!wb_local_sink_begin(&sink, buffer, 0));
    puts("local sink tests passed");
    return 0;
}
