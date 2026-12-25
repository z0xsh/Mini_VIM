#include "buffer.h"
#include <stdlib.h>
#include <string.h>

Buffer *buffer_create(void)//builds a ready-to-use empty 1-line Buffer on heap
{
    Buffer *buf = malloc(sizeof(Buffer)); //Allocates Buffer Struct on the heap, sizeof(Buffer) = 24 bytes
    if (buf == NULL) { //If out of memory, bail out
        return NULL;
    }

    buf->lines = malloc(sizeof(Line)); //Allocates a 1-slot Line array, sizeof(Line) = 24 bytes
    if (buf->lines == NULL) { //if failed, free buffer and bail out
        free(buf);
        return NULL;
    }

    buf->lines[0].text = malloc(16); //Allocating a char array for line 0
    if (buf->lines[0].text == NULL) { //If allocation fails, free every thing
        free(buf->lines);
        free(buf);
        return NULL;
    }

    buf->lines[0].text[0] = '\0'; //Initialize line 0 as a valid empty string
    buf->lines[0].length = 0;
    buf->lines[0].capacity = 16;
    buf->modified = 0; //modification flag
    buf->line_count = 1;//To indicate that there's a line
    return buf;
}

void buffer_free(Buffer *buf)
{
    if (buf == NULL) { //If buf is a null pointer, do nothing
        return;
    }
    for (size_t i = 0; i < buf->line_count; i++) { //Frees every lines's heap
        free(buf->lines[i].text);
    }
    free(buf->lines); //Then free lines struct in buf
    free(buf);//Then free the buffer itself
}

int buffer_insert_char(Buffer *buf, size_t row, size_t col, char c) //inserts a single character c at (row, col) inside an existing line
{
    /* 1. check the position is valid */
    if (buf == NULL || row >= buf->line_count) {
        return 0;
    }
    Line *line = &buf->lines[row];
    if (col > line->length) {
        return 0;
    }

    if (line->length + 2 > line->capacity) { //if there is no room for the new char and '\0'
        size_t new_capacity = line->capacity * 2;
        char *bigger = realloc(line->text, new_capacity); //temporary pointer, protection from faliure of reallocation
        if (bigger == NULL) {// If allocation fails, bye bye
            return 0;
        }
        line->text = bigger;//copying bigger into line->text
        line->capacity = new_capacity;
    }

    /* 3. move the characters after col one step to the right */
    memmove(line->text + col + 1, line->text + col, line->length - col + 1);
                //dest                //source                //length
    /* 4. put the new character in the gap */
    line->text[col] = c;
    line->length++;
    buf->modified = 1; //Indicates that memory text has changed since it was last loaded
    return 1;
}

/* remove the character at (row, col) */
int buffer_delete_char(Buffer *buf, size_t row, size_t col)
{
    if (buf == NULL || row >= buf->line_count) { //Bounds checking
        return 0;
    }
    Line *line = &buf->lines[row]; //line points to the address of the line corresponds to row in buf
    if (col >= line->length) { //if pos is equal or greater than length, return 0
        return 0;
    }
    /* move everything after col one step left (including the '\0') */
    memmove(line->text + col, line->text + col + 1, line->length - col);
    line->length--;
    buf->modified = 1; //Indicates that memory text has changed since it was last loaded
    return 1;
}

/* insert a new line containing `text` so that it becomes line number `row` */
int buffer_insert_line(Buffer *buf, size_t row, const char *text)
{
    if (buf == NULL || text == NULL || row > buf->line_count) {
        return 0;
    }

    /* 1. make a private copy of the text */
    size_t len = strlen(text);
    size_t cap = len + 16;
    char *copy = malloc(cap);
    if (copy == NULL) {
        return 0;
    }
    memcpy(copy, text, len + 1); //copying the new line in a temporary variable

    /* 2. make the array of lines one slot bigger */
    Line *bigger = realloc(buf->lines, (buf->line_count + 1) * sizeof(Line));
    if (bigger == NULL) {
        free(copy);
        return 0;
    }
    buf->lines = bigger; //Adding the extra line

    /* 3. shift the lines after `row` down by one, then fill the gap */
    memmove(&buf->lines[row + 1], &buf->lines[row],
            (buf->line_count - row) * sizeof(Line)); //Shifts line structs from row to row + 1
    buf->lines[row].text = copy; //Adding text to the new line
    buf->lines[row].length = len; //Adding the text length
    buf->lines[row].capacity = cap; //Text capacity
    buf->line_count++;
    buf->modified = 1; 
    return 1;
}

/* delete a whole line (the last remaining line just becomes empty, like Vim) */
int buffer_delete_line(Buffer *buf, size_t row)
{
    if (buf == NULL || row >= buf->line_count) {
        return 0;
    }
    if (buf->line_count == 1) { //Special case never leave 0 lines, clear line 0 in place
        buf->lines[0].text[0] = '\0';
        buf->lines[0].length = 0;
        buf->modified = 1;
        return 1;
    }
    free(buf->lines[row].text);//frees the deleted line's string
    memmove(&buf->lines[row], &buf->lines[row + 1], //shifts the subsequent string by 1 slot
            (buf->line_count - row - 1) * sizeof(Line));
    buf->line_count--;
    buf->modified = 1;
    return 1;
}

/* Enter key: cut the line at `col`, the right part becomes a new line below */
int buffer_split_line(Buffer *buf, size_t row, size_t col)
{
    if (buf == NULL || row >= buf->line_count) {
        return 0;
    }
    if (col > buf->lines[row].length) {
        return 0;
    }
    if (!buffer_insert_line(buf, row + 1, buf->lines[row].text + col)) {
        return 0; //Copies every thing from col to text+col into a new line at row + 1
    }
    buf->lines[row].text[col] = '\0';//Truncates line row at col and updates its length
    buf->lines[row].length = col;
    return 1;
}

/* Backspace at the start of a line: glue line `row` onto the one above it */
int buffer_join_with_previous(Buffer *buf, size_t row)
{
    if (buf == NULL || row == 0 || row >= buf->line_count) { //Can't join row 0 with anything above it
        return 0;
    }
    Line *prev = &buf->lines[row - 1]; 
    Line *cur  = &buf->lines[row];

    size_t needed = prev->length + cur->length + 1;
    if (needed > prev->capacity) {
        char *bigger = realloc(prev->text, needed);
        if (bigger == NULL) {
            return 0;
        }
        prev->text = bigger;
        prev->capacity = needed;
    }
    memcpy(prev->text + prev->length, cur->text, cur->length + 1);
    prev->length += cur->length;

    return buffer_delete_line(buf, row);
}

int buffer_is_modified(const Buffer *buf)
{
    return buf != NULL && buf->modified;
}

void buffer_set_modified(Buffer *buf, int modified)
{
    if (buf != NULL) {
        buf->modified = modified ? 1 : 0;
    }
}




