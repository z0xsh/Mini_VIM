#ifndef MINI_VIM_COMMAND_H
#define MINI_VIM_COMMAND_H

#include <stdbool.h>
#include <stddef.h>

typedef enum {
    CMD_NONE = 0,
    CMD_WRITE,       /* :w  */
    CMD_QUIT,        /* :q  */
    CMD_WRITE_QUIT,  /* :wq */
    CMD_FORCE_QUIT,  /* :q! */
    CMD_UNKNOWN
} CommandType;

typedef struct {
    CommandType type;
    bool should_quit;
    bool should_save;
    bool force;
    char message[128];
} CommandResult;

/* Parse a raw command line (with or without leading ':'). */
CommandType command_parse(const char *raw_cmd);

/* Execute a command string and fill result. */
CommandResult command_execute(const char *raw_cmd, bool is_modified);

#endif /* MINI_VIM_COMMAND_H */