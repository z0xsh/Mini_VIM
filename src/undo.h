#ifndef MINI_VIM_UNDO_H
#define MINI_VIM_UNDO_H

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    char *snapshot;      /* Heap copy of buffer text at this state */
    size_t length;       /* Length of snapshot in bytes */
    size_t cursor_row;   /* Cursor row */
    size_t cursor_col;   /* Cursor column */
} UndoState;

typedef struct {
    UndoState *items;
    size_t count;
    size_t capacity;
} UndoStack;

typedef struct {
    UndoStack undo_stack;
    UndoStack redo_stack;
    size_t saved_undo_count; /* Snapshot count at last save (approximate) */
    bool has_save_marker;
    bool save_lost;
} UndoManager;

void undo_init(UndoManager *mgr);
void undo_free(UndoManager *mgr);
void undo_clear_redo(UndoManager *mgr);

/* Record state BEFORE a mutation so undo can restore it. */
bool undo_push_state(UndoManager *mgr, const char *text, size_t cursor_row, size_t cursor_col);

bool undo_can_undo(const UndoManager *mgr);
bool undo_can_redo(const UndoManager *mgr);

/* Pop previous state into redo stack and return pointer to restored snapshot. */
const UndoState *undo_perform(UndoManager *mgr, const char *current_text,
                              size_t current_row, size_t current_col);

const UndoState *redo_perform(UndoManager *mgr, const char *current_text,
                              size_t current_row, size_t current_col);

void undo_mark_saved(UndoManager *mgr);
bool undo_is_dirty_since_save(const UndoManager *mgr);

#endif /* MINI_VIM_UNDO_H */
