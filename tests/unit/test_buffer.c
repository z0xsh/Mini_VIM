#include <stdio.h>
#include "buffer.h"

int main(void)
{
    Buffer *buf = buffer_create();
    if (buf == NULL) {
        printf("create failed\n");
        return 1;
    }
    printf("lines: %zu\n", buf->line_count);
    printf("length: %zu\n", buf->lines[0].length);
    buffer_free(buf);
    return 0;
}