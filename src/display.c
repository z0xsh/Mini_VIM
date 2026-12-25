#include "display.h"
#include "vim_io.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char  *data;
    size_t len;
    size_t cap;
} RenderBuf;

static int rb_append(RenderBuf *rb, const char *s, size_t n)
{
    if (n == 0) {
        return 1;
    }
    if (rb->len + n > rb->cap) {
        size_t new_cap = (rb->cap == 0) ? 1024 : rb->cap * 2;
        while (new_cap < rb->len + n) {
            new_cap *= 2;
        }
        char *grown = realloc(rb->data, new_cap);
        if (grown == NULL) {
            return 0;
        }
        rb->data = grown;
        rb->cap  = new_cap;
    }
    memcpy(rb->data + rb->len, s, n);
    rb->len += n;
    return 1;
}

static void rb_free(RenderBuf *rb)
{
    free(rb->data);
    rb->data = NULL;
    rb->len  = 0;
    rb->cap  = 0;
}

void display_render(const Editor *ed)
{
    if (ed == NULL || ed->buf == NULL || ed->view_rows <= 0 || ed->view_cols <= 0) {
        return;
    }

        /* first visible column: 0 until the cursor passes the right edge */
    size_t scroll_col = 0;
    if (ed->col >= ed->view_cols) {
        scroll_col = (size_t)(ed->col - ed->view_cols + 1);
    }

    RenderBuf rb = {NULL, 0, 0};

    /* Clear screen and move cursor to top-left */
    rb_append(&rb, "\033[2J\033[H", 7);

    /* Draw visible text rows */
    for (int i = 0; i < ed->view_rows; i++) {
        size_t file_row = (size_t)(ed->scroll_row + i);
        if (file_row < ed->buf->line_count) {
            size_t line_len = ed->buf->lines[file_row].length;
            if (line_len > scroll_col) {
                size_t avail    = line_len - scroll_col;
                size_t show_len = (avail > (size_t)ed->view_cols)
                                ? (size_t)ed->view_cols
                                : avail;
                rb_append(&rb, ed->buf->lines[file_row].text + scroll_col, show_len);
            }
        } else {
            rb_append(&rb, "~", 1);
        }
        rb_append(&rb, "\n", 1);
    }

    /* Draw bottom line (command bar or status bar) */
    char bar[512];
    int bar_len = 0;

    if (ed->mode == MODE_COMMAND) {
        bar_len = snprintf(bar, sizeof(bar), ":%s", ed->cmd_buf);
    } else {
        const char *mode_str = (ed->mode == MODE_INSERT) ? "INSERT" : "NORMAL";
        const char *mod_flag = buffer_is_modified(ed->buf) ? " [+]" : "";
        if (ed->status_msg[0] != '\0') {
            bar_len = snprintf(bar, sizeof(bar), "-- %s -- %s%s | %d,%d | %s",
                               mode_str,
                               ed->filename ? ed->filename : "[No Name]",
                               mod_flag,
                               ed->row + 1,
                               ed->col + 1,
                               ed->status_msg);
        } else {
            bar_len = snprintf(bar, sizeof(bar), "-- %s -- %s%s | %d,%d",
                               mode_str,
                               ed->filename ? ed->filename : "[No Name]",
                               mod_flag,
                               ed->row + 1,
                               ed->col + 1);
        }
    }

    if (bar_len > 0) {
        size_t show_bar = (size_t)bar_len;
        if (show_bar >= sizeof(bar)) {
            show_bar = sizeof(bar) - 1;
        }
        if (show_bar > (size_t)ed->view_cols) {
            show_bar = (size_t)ed->view_cols;
        }
        rb_append(&rb, bar, show_bar);
    }

    /* Flush entire frame at once to prevent flicker */
    if (rb.data != NULL && rb.len > 0) {
        fwrite(rb.data, 1, rb.len, stdout);
        fflush(stdout);
    }
    rb_free(&rb);

    /* Sync real terminal cursor (1-based) */
    if (ed->mode == MODE_COMMAND) {
        int cur_col = 1 + ed->cmd_len;
        if (cur_col > ed->view_cols - 1) {
            cur_col = ed->view_cols - 1;
        }
        move_cursor(ed->view_rows + 1, cur_col + 1);
    } else {
        int scr_row = (ed->row - ed->scroll_row) + 1;
        if (scr_row < 1) {
            scr_row = 1;
        } else if (scr_row > ed->view_rows) {
            scr_row = ed->view_rows;
        }

        int scr_col = ed->col - (int)scroll_col;
        if (scr_col < 0) {
            scr_col = 0;
        } else if (scr_col > ed->view_cols - 1) {
            scr_col = ed->view_cols - 1;
        }
        move_cursor(scr_row, scr_col + 1);
    }
}