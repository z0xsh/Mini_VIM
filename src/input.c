#include "input.h"
#include "command.h"
#include "file_io.h"
#include "vim_io.h"

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

static void clamp_col_normal(Editor *ed)
{
    int len = (int)ed->buf->lines[ed->row].length;
    if (len == 0) {
        ed->col = 0;
    } else if (ed->col >= len) {
        ed->col = len - 1;
    }
    if (ed->col < 0) {
        ed->col = 0;
    }
}

static void apply_desired_col(Editor *ed)
{
    int len = (int)ed->buf->lines[ed->row].length;
    if (len == 0) {
        ed->col = 0;
    } else if (ed->desired_col >= len) {
        ed->col = len - 1;
    } else {
        ed->col = ed->desired_col;
    }
}

static void ensure_insert_snapshot(Editor *ed)
{
    if (!ed->insert_snap_saved) {
        editor_save_undo_snapshot(ed);
        ed->insert_snap_saved = 1;
    }
}

static void do_undo(Editor *ed)
{
    if (!undo_can_undo(&ed->undo)) {
        editor_set_message(ed, "Already at oldest change");
        return;
    }
    char *cur = editor_buffer_to_string(ed->buf);
    if (cur == NULL) {
        editor_set_message(ed, "Error: out of memory");
        return;
    }
    const UndoState *st = undo_perform(&ed->undo, cur, (size_t)ed->row, (size_t)ed->col);
    free(cur);
    if (st == NULL) {
        editor_set_message(ed, "Undo failed");
        return;
    }
    if (!editor_restore_from_string(ed, st->snapshot)) {
        editor_set_message(ed, "Error: out of memory");
        return;
    }
    ed->row = (int)st->cursor_row;
    if (ed->row < 0) {
        ed->row = 0;
    }
    if (ed->row >= (int)ed->buf->line_count) {
        ed->row = (int)ed->buf->line_count - 1;
    }
    ed->col = (int)st->cursor_col;
    clamp_col_normal(ed);
    ed->desired_col = ed->col;
    editor_set_message(ed, "Undone");
}

static void do_redo(Editor *ed)
{
    if (!undo_can_redo(&ed->undo)) {
        editor_set_message(ed, "Already at newest change");
        return;
    }
    char *cur = editor_buffer_to_string(ed->buf);
    if (cur == NULL) {
        editor_set_message(ed, "Error: out of memory");
        return;
    }
    const UndoState *st = redo_perform(&ed->undo, cur, (size_t)ed->row, (size_t)ed->col);
    free(cur);
    if (st == NULL) {
        editor_set_message(ed, "Redo failed");
        return;
    }
    if (!editor_restore_from_string(ed, st->snapshot)) {
        editor_set_message(ed, "Error: out of memory");
        return;
    }
    ed->row = (int)st->cursor_row;
    if (ed->row < 0) {
        ed->row = 0;
    }
    if (ed->row >= (int)ed->buf->line_count) {
        ed->row = (int)ed->buf->line_count - 1;
    }
    ed->col = (int)st->cursor_col;
    clamp_col_normal(ed);
    ed->desired_col = ed->col;
    editor_set_message(ed, "Redone");
}

static void handle_normal(Editor *ed, int key)
{
    ed->status_msg[0] = '\0';

    if (ed->pending_d) {
        ed->pending_d = 0;
        if (key == 'd') {
            if (ed->buf->line_count == 1 && ed->buf->lines[0].length == 0) {
                return;
            }
            editor_save_undo_snapshot(ed);
            buffer_delete_line(ed->buf, (size_t)ed->row);
            if (ed->row >= (int)ed->buf->line_count) {
                ed->row = (int)ed->buf->line_count - 1;
            }
            ed->col = 0;
            ed->desired_col = 0;
        }
        return;
    }

    int line_len = (int)ed->buf->lines[ed->row].length;

    switch (key) {
        case 'h':
            if (ed->col > 0) {
                ed->col--;
            }
            ed->desired_col = ed->col;
            break;

        case 'l':
            if (line_len > 0 && ed->col < line_len - 1) {
                ed->col++;
            }
            ed->desired_col = ed->col;
            break;

        case 'k':
            if (ed->row > 0) {
                ed->row--;
                apply_desired_col(ed);
            }
            break;

        case 'j':
            if (ed->row + 1 < (int)ed->buf->line_count) {
                ed->row++;
                apply_desired_col(ed);
            }
            break;

        case 'x':
            if (line_len > 0) {
                editor_save_undo_snapshot(ed);
                buffer_delete_char(ed->buf, (size_t)ed->row, (size_t)ed->col);
                clamp_col_normal(ed);
                ed->desired_col = ed->col;
            }
            break;

        case 'd':
            ed->pending_d = 1;
            break;

        case 'i':
            ed->insert_snap_saved = 0;
            ed->mode = MODE_INSERT;
            break;

        case 'a':
            ed->insert_snap_saved = 0;
            if (line_len > 0) {
                ed->col++;
            }
            ed->mode = MODE_INSERT;
            break;

        case 'o': {
            char *snap = editor_buffer_to_string(ed->buf);
            if (buffer_insert_line(ed->buf, (size_t)(ed->row + 1), "")) {
                if (snap != NULL) {
                    undo_push_state(&ed->undo, snap, (size_t)ed->row, (size_t)ed->col);
                }
                ed->row++;
                ed->col = 0;
                ed->desired_col = 0;
                ed->insert_snap_saved = 1;
                ed->mode = MODE_INSERT;
            } else {
                editor_set_message(ed, "Error: out of memory");
            }
            free(snap);
            break;
        }

        case 'O': {
            char *snap = editor_buffer_to_string(ed->buf);
            if (buffer_insert_line(ed->buf, (size_t)ed->row, "")) {
                if (snap != NULL) {
                    undo_push_state(&ed->undo, snap, (size_t)ed->row, (size_t)ed->col);
                }
                ed->col = 0;
                ed->desired_col = 0;
                ed->insert_snap_saved = 1;
                ed->mode = MODE_INSERT;
            } else {
                editor_set_message(ed, "Error: out of memory");
            }
            free(snap);
            break;
        }

        case 'u':
            do_undo(ed);
            break;

        case VIM_KEY_CTRL_R:
            do_redo(ed);
            break;

        case ':':
            ed->cmd_len = 0;
            ed->cmd_buf[0] = '\0';
            ed->mode = MODE_COMMAND;
            break;

        default:
            break;
    }
}

static void handle_insert(Editor *ed, int key)
{
    ed->status_msg[0] = '\0';

    if (key >= 32 && key <= 126) {
        ensure_insert_snapshot(ed);
        if (buffer_insert_char(ed->buf, (size_t)ed->row, (size_t)ed->col, (char)key)) {
            ed->col++;
        } else {
            editor_set_message(ed, "Error: out of memory");
        }
    } else if (key == VIM_KEY_ENTER) {
        ensure_insert_snapshot(ed);
        if (buffer_split_line(ed->buf, (size_t)ed->row, (size_t)ed->col)) {
            ed->row++;
            ed->col = 0;
        } else {
            editor_set_message(ed, "Error: out of memory");
        }
    } else if (key == VIM_KEY_BACKSPACE) {
        if (ed->col > 0) {
            ensure_insert_snapshot(ed);
            if (buffer_delete_char(ed->buf, (size_t)ed->row, (size_t)(ed->col - 1))) {
                ed->col--;
            }
        } else if (ed->row > 0) {
            int prev_len = (int)ed->buf->lines[ed->row - 1].length;
            ensure_insert_snapshot(ed);
            if (buffer_join_with_previous(ed->buf, (size_t)ed->row)) {
                ed->row--;
                ed->col = prev_len;
            }
        }
    } else if (key == VIM_KEY_ESC) {
        ed->mode = MODE_NORMAL;
        ed->insert_snap_saved = 0;
        if (ed->col > 0) {
            ed->col--;
        }
        clamp_col_normal(ed);
        ed->desired_col = ed->col;
    }
}

static void handle_command(Editor *ed, int key)
{
    if (key >= 32 && key <= 126) {
        if (ed->cmd_len < CMD_BUF_SIZE - 1) {
            ed->cmd_buf[ed->cmd_len++] = (char)key;
            ed->cmd_buf[ed->cmd_len]   = '\0';
        }
    } else if (key == VIM_KEY_BACKSPACE) {
        if (ed->cmd_len > 0) {
            ed->cmd_buf[--ed->cmd_len] = '\0';
        } else {
            ed->mode = MODE_NORMAL;
        }
    } else if (key == VIM_KEY_ESC) {
        ed->cmd_len = 0;
        ed->cmd_buf[0] = '\0';
        ed->mode = MODE_NORMAL;
    } else if (key == VIM_KEY_ENTER) {
        bool is_modified = (buffer_is_modified(ed->buf) != 0);
        CommandResult res = command_execute(ed->cmd_buf, is_modified);

        ed->cmd_len = 0;
        ed->cmd_buf[0] = '\0';
        ed->mode = MODE_NORMAL;

        if (res.should_save) {
            FileStatus st = file_save(ed->buf, ed->filename);
            if (st == FILE_OK) {
                buffer_set_modified(ed->buf, 0);
                undo_mark_saved(&ed->undo);
                if (res.message[0] != '\0') {
                    editor_set_message(ed, "%s", res.message);
                } else {
                    editor_set_message(ed, "\"%s\" written", ed->filename);
                }
                if (res.should_quit) {
                    ed->running = 0;
                }
            } else {
                editor_set_message(ed, "%s", file_status_message(st));
            }
        } else {
            if (res.message[0] != '\0') {
                editor_set_message(ed, "%s", res.message);
            }
            if (res.should_quit) {
                ed->running = 0;
            }
        }
    }
}

void input_handle_key(Editor *ed, int key)
{
    if (ed == NULL || ed->buf == NULL) {
        return;
    }

    switch (ed->mode) {
        case MODE_NORMAL:  handle_normal(ed, key);  break;
        case MODE_INSERT:  handle_insert(ed, key);  break;
        case MODE_COMMAND: handle_command(ed, key); break;
    }
}