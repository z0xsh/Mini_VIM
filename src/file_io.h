#ifndef FILE_IO_H
#define FILE_IO_H

#include "buffer.h"

typedef enum {
    FILE_OK = 0,
    FILE_NEW,              /* file does not exist yet: empty buffer */
    FILE_ERR_OPEN,         /* cannot open (no permission, ...) */
    FILE_ERR_READ,         /* read error */
    FILE_ERR_WRITE,        /* write error */
    FILE_ERR_MEMORY,       /* out of memory */
    FILE_ERR_UNSUPPORTED   /* tab, non-ASCII, ... : we refuse */
} FileStatus;

/* On FILE_OK or FILE_NEW, *out holds a new buffer (free it with buffer_free).
   On any error, *out is NULL. */
FileStatus file_load(const char *path, Buffer **out);

FileStatus file_save(const Buffer *buf, const char *path);

const char *file_status_message(FileStatus status);

#endif
