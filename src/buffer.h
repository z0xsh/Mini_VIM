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
    int modified;
} Buffer;

Buffer *buffer_create(void);
void    buffer_free(Buffer *buf);

int buffer_insert_char(Buffer *buf, size_t row, size_t col, char c);
int buffer_delete_char(Buffer *buf, size_t row, size_t col);
int buffer_insert_line(Buffer *buf, size_t row, const char *text);
int buffer_delete_line(Buffer *buf, size_t row);
int buffer_split_line(Buffer *buf, size_t row, size_t col);
int buffer_join_with_previous(Buffer *buf, size_t row);

int buffer_delete_char(Buffer *buf, size_t row, size_t col);
int buffer_insert_line(Buffer *buf, size_t row, const char *text);
int buffer_delete_line(Buffer *buf, size_t row);
int buffer_split_line(Buffer *buf, size_t row, size_t col);
int buffer_join_with_previous(Buffer *buf, size_t row);

int  buffer_is_modified(const Buffer *buf);
void buffer_set_modified(Buffer *buf, int modified);
#endif