#include "command.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

static const char *trim_leading_spaces(const char *s) {
    while (*s != '\0' && isspace((unsigned char)*s)) {
        s++;
    }
    return s;
}

static void copy_trimmed_no_trailing_space(char *dst, size_t dst_size, const char *src) {
    if (dst_size == 0) {
        return;
    }

    src = trim_leading_spaces(src);
    if (*src == ':') {
        src++;
        src = trim_leading_spaces(src);
    }

    size_t len = strlen(src);
    while (len > 0 && isspace((unsigned char)src[len - 1])) {
        len--;
    }

    if (len >= dst_size) {
        len = dst_size - 1;
    }
    memcpy(dst, src, len);
    dst[len] = '\0';
}

CommandType command_parse(const char *raw_cmd) {
    if (raw_cmd == NULL) {
        return CMD_NONE;
    }

    char clean[128];
    copy_trimmed_no_trailing_space(clean, sizeof(clean), raw_cmd);

    if (clean[0] == '\0') {
        return CMD_NONE;
    }
    if (strcmp(clean, "w") == 0) {
        return CMD_WRITE;
    }
    if (strcmp(clean, "q") == 0) {
        return CMD_QUIT;
    }
    if (strcmp(clean, "wq") == 0 || strcmp(clean, "x") == 0) {
        return CMD_WRITE_QUIT;
    }
    if (strcmp(clean, "q!") == 0) {
        return CMD_FORCE_QUIT;
    }

    return CMD_UNKNOWN;
}

CommandResult command_execute(const char *raw_cmd, bool is_modified) {
    CommandResult res;
    memset(&res, 0, sizeof(res));
    res.type = command_parse(raw_cmd);

    switch (res.type) {
        case CMD_NONE:
            res.message[0] = '\0';
            break;

        case CMD_WRITE:
            res.should_save = true;
            snprintf(res.message, sizeof(res.message), "Write requested");
            break;

        case CMD_QUIT:
            if (is_modified) {
                res.should_quit = false;
                snprintf(res.message, sizeof(res.message),
                         "No write since last change (add ! to override)");
            } else {
                res.should_quit = true;
            }
            break;

        case CMD_WRITE_QUIT:
            res.should_save = true;
            res.should_quit = true;
            break;

        case CMD_FORCE_QUIT:
            res.force = true;
            res.should_quit = true;
            break;

        case CMD_UNKNOWN:
        default: {
            char clean[64];
            copy_trimmed_no_trailing_space(clean, sizeof(clean), raw_cmd ? raw_cmd : "");
            snprintf(res.message, sizeof(res.message), "Not an editor command: %s", clean);
            break;
        }
    }

    return res;
}

