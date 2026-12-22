#include <stdio.h>
#include "buffer.h"

int main(void)
{
    Buffer *buf = buffer_create();
    if (buf == NULL) {
        return 1;
    }

    buffer_insert_char(buf, 0, 0, 'a');
    buffer_insert_char(buf, 0, 1, 'c');
    buffer_insert_char(buf, 0, 1, 'b');
    printf("%s\n", buf->lines[0].text);          /* abc */

    for (int i = 0; i < 100; i++) {              /* forces growing */
        buffer_insert_char(buf, 0, 0, 'z');
    }
    printf("length: %zu\n", buf->lines[0].length);   /* 103 */

    printf("bad position: %d\n", buffer_insert_char(buf, 0, 999, 'x'));  /* 0 */

    buffer_free(buf);
    return 0;
}