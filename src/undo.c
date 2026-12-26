#include "undo.h"

#include <stdlib.h>
#include <string.h>

static void stack_init(UndoStack *stack) {
    stack->items = NULL;
    stack->count = 0;
    stack->capacity = 0;
}

static void stack_free(UndoStack *stack) {
    if (stack == NULL) {
        return;
    }
    for (size_t i = 0; i < stack->count; i++) {
        free(stack->items[i].snapshot);
    }
    free(stack->items);
    stack->items = NULL;
    stack->count = 0;
    stack->capacity = 0;
}

static bool stack_push(UndoStack *stack, const char *text, size_t row, size_t col) {
    if (stack == NULL || text == NULL) {
        return false;
    }

    if (stack->count == stack->capacity) {
        size_t new_cap = (stack->capacity == 0) ? 16 : stack->capacity * 2;
        UndoState *grown = realloc(stack->items, new_cap * sizeof(UndoState));
        if (grown == NULL) {
            return false;
        }
        stack->items = grown;
        stack->capacity = new_cap;
    }

    size_t len = strlen(text);
    char *copy = malloc(len + 1);
    if (copy == NULL) {
        return false;
    }
    memcpy(copy, text, len + 1);

    UndoState *slot = &stack->items[stack->count];
    slot->snapshot = copy;
    slot->length = len;
    slot->cursor_row = row;
    slot->cursor_col = col;
    stack->count++;
    return true;
}

static bool stack_pop(UndoStack *stack, UndoState *out) {
    if (stack == NULL || stack->count == 0 || out == NULL) {
        return false;
    }
    stack->count--;
    *out = stack->items[stack->count];
    return true;
}

void undo_init(UndoManager *mgr) {
    if (mgr == NULL) {
        return;
    }
    stack_init(&mgr->undo_stack);
    stack_init(&mgr->redo_stack);
    mgr->saved_undo_count = 0;
    mgr->has_save_marker = true;
    mgr->save_lost = false;

}

void undo_free(UndoManager *mgr) {
    if (mgr == NULL) {
        return;
    }
    stack_free(&mgr->undo_stack);
    stack_free(&mgr->redo_stack);
    mgr->saved_undo_count = 0;
    mgr->has_save_marker = false;
}

void undo_clear_redo(UndoManager *mgr) {
    if (mgr == NULL) {
        return;
    }
    stack_free(&mgr->redo_stack);
}

bool undo_push_state(UndoManager *mgr, const char *text, size_t cursor_row, size_t cursor_col) {
    if (mgr == NULL || text == NULL) {
        return false;
    }
    bool lost = mgr->undo_stack.count < mgr->saved_undo_count;
    if (!stack_push(&mgr->undo_stack, text, cursor_row, cursor_col)) {
        return false;
    }
    if (lost) {
        mgr->save_lost = true;
    }
    undo_clear_redo(mgr);
    return true;
}

bool undo_can_undo(const UndoManager *mgr) {
    return mgr != NULL && mgr->undo_stack.count > 0;
}

bool undo_can_redo(const UndoManager *mgr) {
    return mgr != NULL && mgr->redo_stack.count > 0;
}

const UndoState *undo_perform(UndoManager *mgr, const char *current_text,
                              size_t current_row, size_t current_col) {
    if (!undo_can_undo(mgr) || current_text == NULL) {
        return NULL;
    }

    if (!stack_push(&mgr->redo_stack, current_text, current_row, current_col)) {
        return NULL;
    }

    static UndoState current_out = {0};
    free(current_out.snapshot);
    memset(&current_out, 0, sizeof(current_out));

    UndoState popped;
    if (!stack_pop(&mgr->undo_stack, &popped)) {
        return NULL;
    }

    current_out = popped;
    return &current_out;
}

const UndoState *redo_perform(UndoManager *mgr, const char *current_text,
                              size_t current_row, size_t current_col) {
    if (!undo_can_redo(mgr) || current_text == NULL) {
        return NULL;
    }

    if (!stack_push(&mgr->undo_stack, current_text, current_row, current_col)) {
        return NULL;
    }

    static UndoState current_out = {0};
    free(current_out.snapshot);
    memset(&current_out, 0, sizeof(current_out));

    UndoState popped;
    if (!stack_pop(&mgr->redo_stack, &popped)) {
        return NULL;
    }

    current_out = popped;
    return &current_out;
}

void undo_mark_saved(UndoManager *mgr) {
    if (mgr == NULL) {
        return;
    }
    mgr->saved_undo_count = mgr->undo_stack.count;
    mgr->has_save_marker = true;
    mgr->save_lost = false;
}

bool undo_is_dirty_since_save(const UndoManager *mgr) {
    if (mgr == NULL || !mgr->has_save_marker) {
        return false;
    }
    return mgr->save_lost || mgr->undo_stack.count != mgr->saved_undo_count;
}
