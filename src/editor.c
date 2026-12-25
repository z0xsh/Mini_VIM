#include "editor.h"
#include "display.h"
#include "file_io.h"
#include "input.h"
#include "vim_io.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int editor_init(Editor *ed, const char *filename)
{
    if (ed == NULL || filename == NULL || filename[0] == '\0') {
        fprintf(stderr, "Error: invalid filename\n");
        return -1;
    }

    memset(ed, 0, sizeof(*ed));
    ed->filename  = filename;
    ed->view_rows = VIEW_ROWS_DEFAULT;
    ed->view_cols = VIEW_COLS_DEFAULT;
    ed->mode      = MODE_NORMAL;
    ed->running   = 1;

    undo_init(&ed->undo);

    FileStatus st = file_load(filename, &ed->buf);
    if (st != FILE_OK && st != FILE_NEW) {
        fprintf(stderr, "%s: %s\n", filename, file_status_message(st));
        undo_free(&ed->undo);
        return -1;
    }

    if (st == FILE_NEW) {
        editor_set_message(ed, "\"%s\" [New File]", filename);
    }

    undo_mark_saved(&ed->undo);
    return 0;
}

void editor_free(Editor *ed)
{
    if (ed == NULL) {
        return;
    }
    undo_free(&ed->undo);
    buffer_free(ed->buf);
    ed->buf = NULL;
}

void editor_set_message(Editor *ed, const char *fmt, ...)
{
    if (ed == NULL || fmt == NULL) {
        return;
    }
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(ed->status_msg, sizeof(ed->status_msg), fmt, ap);
    va_end(ap);
}

void editor_update_scroll(Editor *ed)
{
    if (ed == NULL || ed->view_rows <= 0) {
        return;
    }
    if (ed->row < ed->scroll_row) {
        ed->scroll_row = ed->row;
    }
    if (ed->row >= ed->scroll_row + ed->view_rows) {
        ed->scroll_row = ed->row - ed->view_rows + 1;
    }
    if (ed->scroll_row < 0) {
        ed->scroll_row = 0;
    }
}

void editor_run(Editor *ed)
{
    if (ed == NULL) {
        return;
    }
    while (ed->running) {
        editor_update_scroll(ed);
        display_render(ed);

        int key = read_key();
        if (key == VIM_KEY_EOF) {
            break;
        }
        input_handle_key(ed, key);
    }
}

char *editor_buffer_to_string(const Buffer *buf)
{
    if (buf == NULL || buf->line_count == 0) {
        char *empty = malloc(1);
        if (empty != NULL) {
            empty[0] = '\0';
        }
        return empty;
    }

    size_t total = 0;
    for (size_t i = 0; i < buf->line_count; i++) {
        total += buf->lines[i].length;
        if (i + 1 < buf->line_count) {
            total += 1;
        }
    }

    char *out = malloc(total + 1);
    if (out == NULL) {
        return NULL;
    }

    size_t pos = 0;
    for (size_t i = 0; i < buf->line_count; i++) {
        size_t len = buf->lines[i].length;
        if (len > 0) {
            memcpy(out + pos, buf->lines[i].text, len);
            pos += len;
        }
        if (i + 1 < buf->line_count) {
            out[pos++] = '\n';
        }
    }
    out[pos] = '\0';
    return out;
}

int editor_restore_from_string(Editor *ed, const char *text)
{
    if (ed == NULL || text == NULL) {
        return 0;
    }

    Buffer *new_buf = buffer_create();
    if (new_buf == NULL) {
        return 0;
    }

    const char *p = text;
    size_t row = 0;
    while (*p != '\0') {
        if (*p == '\n') {
            if (!buffer_insert_line(new_buf, new_buf->line_count, "")) {
                buffer_free(new_buf);
                return 0;
            }
            row++;
        } else {
            size_t col = new_buf->lines[row].length;
            if (!buffer_insert_char(new_buf, row, col, *p)) {
                buffer_free(new_buf);
                return 0;
            }
        }
        p++;
    }

    buffer_set_modified(new_buf, undo_is_dirty_since_save(&ed->undo) ? 1 : 0);
    buffer_free(ed->buf);
    ed->buf = new_buf;
    return 1;
}

void editor_save_undo_snapshot(Editor *ed)
{
    if (ed == NULL || ed->buf == NULL) {
        return;
    }
    char *snap = editor_buffer_to_string(ed->buf);
    if (snap == NULL) {
        return;
    }
    undo_push_state(&ed->undo, snap, (size_t)ed->row, (size_t)ed->col);
    free(snap);
}