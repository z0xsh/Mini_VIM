#ifndef BUFFER_H
#define BUFFER_H

#include <stddef.h>

typedef struct {
    char  *text;
    size_t length;
    size_t capacity;
} Line;

typedef struct {
    Line  *lines;
    size_t line_count;
} Buffer;

Buffer *buffer_create(void);
void    buffer_free(Buffer *buf);

#endif
