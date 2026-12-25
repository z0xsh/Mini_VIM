#include "file_io.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* printable ASCII only */
static int is_allowed_char(int c)
{
    return c >= 32 && c <= 126;
}

FileStatus file_load(const char *path, Buffer **out)
{
    if (path == NULL || out == NULL) {
        return FILE_ERR_OPEN;
    }
    *out = NULL;

    Buffer *buf = buffer_create();          /* starts with one empty line */
    if (buf == NULL) {
        return FILE_ERR_MEMORY;
    }

    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        if (errno == ENOENT) {              /* file does not exist: fine */
            *out = buf;
            return FILE_NEW;
        }
        buffer_free(buf);
        return FILE_ERR_OPEN;
    }

    FileStatus status = FILE_OK;
    int last = 0;                           /* the last character we read */
    int c;

    while ((c = fgetc(fp)) != EOF) {
        size_t row = buf->line_count - 1;   /* the line we are filling */

        if (c == '\n') {
            if (!buffer_insert_line(buf, buf->line_count, "")) {
                status = FILE_ERR_MEMORY;
                break;
            }
        } else if (is_allowed_char(c)) {
            if (!buffer_insert_char(buf, row, buf->lines[row].length, (char)c)) {
                status = FILE_ERR_MEMORY;
                break;
            }
        } else {
            status = FILE_ERR_UNSUPPORTED;
            break;
        }
        last = c;
    }

    if (status == FILE_OK && ferror(fp)) {
        status = FILE_ERR_READ;
    }
    fclose(fp);

    if (status != FILE_OK) {
        buffer_free(buf);                   /* throw everything away */
        return status;
    }

    /* "a\nb\n" is 2 lines, not 3: drop the empty line after the last \n */
    if (last == '\n') {
        buffer_delete_line(buf, buf->line_count - 1);
    }

    buffer_set_modified(buf, 0);
    *out = buf;
    return FILE_OK;
}

FileStatus file_save(const Buffer *buf, const char *path)
{
    if (buf == NULL || path == NULL) {
        return FILE_ERR_WRITE;
    }

    /* write to "path.tmp" first, so a failure never damages the real file */
    size_t size = strlen(path) + 5;
    char *tmp = malloc(size);
    if (tmp == NULL) {
        return FILE_ERR_MEMORY;
    }
    snprintf(tmp, size, "%s.tmp", path);

    FILE *fp = fopen(tmp, "w");
    if (fp == NULL) {
        free(tmp);
        return FILE_ERR_OPEN;
    }

    int ok = 1;
    for (size_t i = 0; i < buf->line_count; i++) {
        size_t len = buf->lines[i].length;
        if (fwrite(buf->lines[i].text, 1, len, fp) != len ||
            fputc('\n', fp) == EOF) {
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
