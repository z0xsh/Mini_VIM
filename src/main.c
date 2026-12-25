#include "editor.h"
#include "vim_io.h"
#include <stdio.h>

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <filename>\n", argv[0]);
        return 1;
    }

    Editor ed;
    if (editor_init(&ed, argv[1]) != 0) {
        return 1;
    }

    editor_run(&ed);
    editor_free(&ed);
    clear_screen();
    return 0;
}
