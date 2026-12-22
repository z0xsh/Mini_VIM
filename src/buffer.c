#include "buffer.h"
#include <stdlib.h>
#include <string.h>

Buffer *buffer_create(void)
{
    Buffer *buf = malloc(sizeof(Buffer));
    if (buf == NULL) {
        return NULL;
    }

    buf->lines = malloc(sizeof(Line));
    if (buf->lines == NULL) {
        free(buf);
        return NULL;
    }

    buf->lines[0].text = malloc(16);
    if (buf->lines[0].text == NULL) {
        free(buf->lines);
        free(buf);
        return NULL;
    }

    buf->lines[0].text[0] = '\0';
    buf->lines[0].length = 0;
    buf->lines[0].capacity = 16;
    buf->line_count = 1;
    return buf;
}

void buffer_free(Buffer *buf)
{
    if (buf == NULL) {
        return;
    }
    for (size_t i = 0; i < buf->line_count; i++) {
        free(buf->lines[i].text);
    }
    free(buf->lines);
    free(buf);
}

int buffer_insert_char(Buffer *buf, size_t row, size_t col, char c)
{
    /* 1. check the position is valid */
    if (buf == NULL || row >= buf->line_count) {
        return 0;
    }
    Line *line = &buf->lines[row];
    if (col > line->length) {
        return 0;
    }

    /* 2. if the line is full, make it twice as big */
    if (line->length + 2 > line->capacity) {
        size_t new_capacity = line->capacity * 2;
        char *bigger = realloc(line->text, new_capacity);
        if (bigger == NULL) {
            return 0;
        }
        line->text = bigger;
        line->capacity = new_capacity;
    }

    /* 3. move the characters after col one step to the right */
    memmove(line->text + col + 1, line->text + col, line->length - col + 1);

    /* 4. put the new character in the gap */
    line->text[col] = c;
    line->length++;
    return 1;
}




