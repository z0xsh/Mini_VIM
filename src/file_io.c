#include "file_io.h"

#include <errno.h> //A library for indicating error codes
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* printable ASCII only */
static int is_allowed_char(int c)
{
    return c >= 32 && c <= 126;
}

FileStatus file_load(const char *path, Buffer **out) //pointer out stores the address of another pointer
{
    if (path == NULL || out == NULL) {
        return FILE_ERR_OPEN;
    }
    *out = NULL;

    Buffer *buf = buffer_create();          //Allocates a fresh buffer
    if (buf == NULL) {
        return FILE_ERR_MEMORY;
    }

    FILE *fp = fopen(path, "r"); //reads a file given (path) 
    if (fp == NULL) {
        if (errno == ENOENT) {              //If file doesn't exist yet (ENOENT) return empty buffer
            *out = buf;
            return FILE_NEW;
        }
        buffer_free(buf);   // any other failure except (ENOENT), frees buf and returns FILE_ERR_OPEN
        return FILE_ERR_OPEN;
    }

    FileStatus status = FILE_OK; //status tracks whether reading stays valid
    int last = 0;                           /* the last character we read */
    int c;

    while ((c = fgetc(fp)) != EOF) { //Taking all contents of file until reaching EOF
        size_t row = buf->line_count - 1;   /* the line we are filling */

        if (c == '\n') {
            if (!buffer_insert_line(buf, buf->line_count, "")) { //if memory is full, then output memory error
                status = FILE_ERR_MEMORY;
                break;
            }
        } 
        else if (is_allowed_char(c)) { //Append printable ASCII at the end of the line
            if (!buffer_insert_char(buf, row, buf->lines[row].length, (char)c)) { //if cannot insert a new line, err memory
                status = FILE_ERR_MEMORY;
                break;
            }
        } 
        else {
            status = FILE_ERR_UNSUPPORTED; //if character isn't allowed_char, abort with FILE_ERR_UNSUPPORTED
            break;
        }
        last = c;
    }

    if (status == FILE_OK && ferror(fp)) {  //checks if the stream hit a read error
        status = FILE_ERR_READ;
    }
    fclose(fp);

    if (status != FILE_OK) {
        buffer_free(buf);                   /* throw everything away */
        return status;
    }

    // "a\nb\n" is 2 lines, not 3: drop the empty line after the last \n 
    if (last == '\n') {
        buffer_delete_line(buf, buf->line_count - 1);
    }

    buffer_set_modified(buf, 0);
    *out = buf; //hands buf to the caller
    return FILE_OK;
}

FileStatus file_save(const Buffer *buf, const char *path)
{
    if (buf == NULL || path == NULL) { //Reject null pointers
        return FILE_ERR_WRITE;
    }

    // write to "path.tmp" first, so a failure never damages the real file 
    size_t size = strlen(path) + 5; //Calculating the exact buffer size needed for path.tmp + null terminator
    char *tmp = malloc(size);
    if (tmp == NULL) {
        return FILE_ERR_MEMORY;
    }
    snprintf(tmp, size, "%s.tmp", path);//writing string %s.tmp to buffer tmp, snprintf is a safer alternative to sprintf

    FILE *fp = fopen(tmp, "w"); //opens tmp file for writing
    if (fp == NULL) {
        free(tmp); //if opening fails, free tmp
        return FILE_ERR_OPEN;
    }

    int ok = 1;
    for (size_t i = 0; i < buf->line_count; i++) { //Loops through every Line in the Buffer from row 0 to line_count-1
        size_t len = buf->lines[i].length; //grab length of the current line
        if (fwrite(buf->lines[i].text, 1, len, fp) != len || fputc('\n', fp) == EOF) { //writes text into fp, if total bytes written != len or if fputc hit EOF
            ok = 0;
            break;
        }
    }
    if (fclose(fp) != 0) {
        ok = 0;
    }

    /* only now replace the real file (Windows rename fails if target exists) */
#ifdef _WIN32
    if (ok) {
        (void)remove(path);
    }
#endif
    if (ok && rename(tmp, path) != 0) {
        ok = 0;
    }
    if (!ok) {
        remove(tmp);
    }
    free(tmp);
    return ok ? FILE_OK : FILE_ERR_WRITE;
}

const char *file_status_message(FileStatus status)
{
    switch (status) {
        case FILE_OK:              return "OK";
        case FILE_NEW:             return "New file";
        case FILE_ERR_OPEN:        return "Error: cannot open file";
        case FILE_ERR_READ:        return "Error: cannot read file";
        case FILE_ERR_WRITE:       return "Error: cannot write file";
        case FILE_ERR_MEMORY:      return "Error: out of memory";
        case FILE_ERR_UNSUPPORTED: return "Error: file has unsupported characters";
    }
    return "Unknown error";
}
