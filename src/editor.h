#ifndef EDITOR_H
#define EDITOR_H

#include "buffer.h"
#include "undo.h"

#define VIEW_ROWS_DEFAULT 24
#define VIEW_COLS_DEFAULT 80
#define CMD_BUF_SIZE      256
#define STATUS_MSG_SIZE   128

typedef enum {
    MODE_NORMAL = 0,
    MODE_INSERT,
    MODE_COMMAND
} EditorMode;

typedef struct {
    Buffer      *buf;
    UndoManager  undo;
    const char  *filename;
    int          row;
    int          col;
    int          desired_col;
    int          scroll_row;
    int          view_rows;
    int          view_cols;
    EditorMode   mode;
    int          pending_d;
    int          insert_snap_saved;
    int          running;
    char         cmd_buf[CMD_BUF_SIZE];
    int          cmd_len;
    char         status_msg[STATUS_MSG_SIZE];
} Editor;

int  editor_init(Editor *ed, const char *filename);
void editor_free(Editor *ed);
void editor_set_message(Editor *ed, const char *fmt, ...);
void editor_update_scroll(Editor *ed);
void editor_run(Editor *ed);

char *editor_buffer_to_string(const Buffer *buf);
int   editor_restore_from_string(Editor *ed, const char *text);
void  editor_save_undo_snapshot(Editor *ed);

#endif /* EDITOR_H */