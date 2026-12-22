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

    buffer_insert_line(buf, 1, "world");                  /* lines: ..., world */
    buffer_split_line(buf, 1, 2);                         /* "wo" / "rld" */
    printf("%zu lines: %s | %s\n", buf->line_count,
        buf->lines[1].text, buf->lines[2].text);       /* wo | rld */
    buffer_join_with_previous(buf, 2);                    /* back to "world" */
    printf("%s\n", buf->lines[1].text);                   /* world */
    buffer_delete_char(buf, 1, 0);
    printf("%s\n", buf->lines[1].text);                   /* orld */
    buffer_delete_line(buf, 1);
    printf("%zu lines\n", buf->line_count);               /* 1 lines */ 


    buffer_free(buf);
    return 0;
}

