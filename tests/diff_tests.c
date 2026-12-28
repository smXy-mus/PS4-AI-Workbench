#define _XOPEN_SOURCE 700
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "workspace/diff.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    char output[4096];
    size_t length = 0;
    const char* expected =
        "--- before.txt\n"
        "+++ after.txt\n"
        "@@ -1,3 +1,3 @@\n"
        " one\n"
        "-two\n"
        "+TWO\n"
        " three\n";

    assert(wb_diff_unified("one\ntwo\nthree\n", 14,
                           "one\nTWO\nthree\n", 14,
                           "before.txt", "after.txt",
                           output, sizeof(output), &length));
    assert(length == strlen(expected));
    assert(!strcmp(output, expected));

    assert(wb_diff_unified("last", 4, "last\n", 5, "a", "b",
                           output, sizeof(output), &length));
    assert(strstr(output, "-last\n\\ No newline at end of file\n"));
    assert(strstr(output, "+last\n"));

    assert(wb_diff_unified("", 0, "new\n", 4, "empty", "new",
                           output, sizeof(output), &length));
    assert(strstr(output, "+new\n"));

    assert(!wb_diff_unified("a\0b", 3, "x", 1, "a", "b",
                            output, sizeof(output), &length));
    assert(!wb_diff_unified("one\n", 4, "two\n", 4, "a", "b",
                            output, 8, &length));
    puts("diff tests passed");
    return 0;
}
