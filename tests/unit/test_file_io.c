#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "buffer.h"
#include "file_io.h"

static void write_text(const char *path, const char *text)
{
    FILE *fp = fopen(path, "w");
    assert(fp != NULL);
    fputs(text, fp);
    fclose(fp);
}

int main(void)
{
    Buffer *buf = NULL;

    /* normal file */
    write_text("t.txt", "hello\nworld\n");
    assert(file_load("t.txt", &buf) == FILE_OK);
    assert(buf->line_count == 2);
    assert(strcmp(buf->lines[0].text, "hello") == 0);
    assert(strcmp(buf->lines[1].text, "world") == 0);
    buffer_free(buf);

    /* no newline at the end */
    write_text("t.txt", "a\nb");
    assert(file_load("t.txt", &buf) == FILE_OK);
    assert(buf->line_count == 2);
    buffer_free(buf);

    /* empty file */
    write_text("t.txt", "");
    assert(file_load("t.txt", &buf) == FILE_OK);
    assert(buf->line_count == 1 && buf->lines[0].length == 0);
    buffer_free(buf);

    /* file that does not exist */
    remove("nofile.txt");
    assert(file_load("nofile.txt", &buf) == FILE_NEW);
    assert(buf->line_count == 1);
    buffer_free(buf);

    /* tab: refused, nothing loaded */
    write_text("t.txt", "a\tb\n");
    assert(file_load("t.txt", &buf) == FILE_ERR_UNSUPPORTED);
    assert(buf == NULL);

    /* long line of 500 characters */
    char longline[502];
    memset(longline, 'x', 500);
    longline[500] = '\n';
    longline[501] = '\0';
    write_text("t.txt", longline);
    assert(file_load("t.txt", &buf) == FILE_OK);
    assert(buf->lines[0].length == 500);
    buffer_free(buf);

    /* save and load again */
    write_text("t.txt", "one\ntwo\nthree\n");
    assert(file_load("t.txt", &buf) == FILE_OK);
    assert(buffer_insert_char(buf, 1, 0, 'X'));
    assert(file_save(buf, "out.txt") == FILE_OK);
    buffer_free(buf);
    assert(file_load("out.txt", &buf) == FILE_OK);
    assert(buf->line_count == 3);
    assert(strcmp(buf->lines[1].text, "Xtwo") == 0);
    buffer_free(buf);

    remove("t.txt");
    remove("out.txt");
    printf("All file_io tests passed.\n");
    return 0;
}