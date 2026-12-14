/*
 * vim_io.h -- terminal helper for the Mini-Vim project.   DO NOT MODIFY.
 *
 * Functions
 *   int  read_key(void)
 *        Waits for ONE keystroke (no Enter needed) and returns it.
 *        Returns VIM_KEY_EOF (-1) when the input has ended.
 *   void clear_screen(void)
 *        Clears the screen and moves the cursor to the top-left corner.
 *   void move_cursor(int row, int col)
 *        Moves the terminal cursor to 1-based (row, col).
 *   int  vim_read_line(char *buf, size_t size)
 *        Reads one line typed by the user (the terminal echoes it and handles
 *        Backspace for you). Stores it in buf WITHOUT the newline.
 *        Returns 0 on success, -1 if the input has ended.
 *   void vim_init(void)
 *        Optional. Called automatically by read_key / vim_read_line.
 *
 * What read_key returns
 *   0..255           the byte typed (printable ASCII is 32..126; Ctrl-R is 18)
 *   VIM_KEY_ENTER    Enter, always '\n' on every platform
 *   VIM_KEY_BACKSPACE  Backspace, always 127 on every platform
 *   VIM_KEY_ESC      the Esc key (27)
 *   VIM_KEY_UP/DOWN/LEFT/RIGHT/HOME/END/DELETE
 *                    special keys, returned as values above 255 so they can
 *                    never be mistaken for text. You may ignore them.
 *   VIM_KEY_UNKNOWN  any other special key sequence
 *   VIM_KEY_EOF      end of input (-1)
 *
 * Notes
 *   - The return type is int, not char: store the result in an int, otherwise
 *     VIM_KEY_EOF and the special keys cannot be represented.
 *   - Your program must stop when read_key returns VIM_KEY_EOF.
 *   - The terminal is put in raw mode once and restored automatically when the
 *     program exits (also on Ctrl-C and on most crashes). If a crash leaves
 *     your terminal without echo, type `reset` and press Enter.
 *   - Input can also be piped in (e.g. a keystroke script); then the keys are
 *     returned exactly as they appear in the input.
 *   - This header may be included from several .c files.
 */
#ifndef VIM_IO_H
#define VIM_IO_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    VIM_KEY_EOF       = -1,
    VIM_KEY_CTRL_R    = 18,
    VIM_KEY_ESC       = 27,
    VIM_KEY_ENTER     = '\n',
    VIM_KEY_BACKSPACE = 127,
    VIM_KEY_UP        = 256,
    VIM_KEY_DOWN,
    VIM_KEY_LEFT,
    VIM_KEY_RIGHT,
    VIM_KEY_HOME,
    VIM_KEY_END,
    VIM_KEY_DELETE,
    VIM_KEY_UNKNOWN
};

/* Same key on every platform: Enter -> '\n', Backspace/Ctrl-H -> 127. */
static inline int vim__normalize(int c) {
    if (c == EOF) return VIM_KEY_EOF;
    if (c == '\r' || c == '\n') return VIM_KEY_ENTER;
    if (c == 8 || c == 127) return VIM_KEY_BACKSPACE;
    return c;
}

/* ===================================================================== */
#ifdef _WIN32
/* ===================================================================== */

#include <conio.h>
#include <io.h>
#include <windows.h>

#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif

static int vim__vt_ok = -1;           /* -1: not initialised, 0: no, 1: yes */

static inline void vim_init(void) {
    HANDLE h;
    DWORD mode = 0;
    if (vim__vt_ok != -1) return;
    vim__vt_ok = 0;
    h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (h != INVALID_HANDLE_VALUE && GetConsoleMode(h, &mode) &&
        SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING))
        vim__vt_ok = 1;
}

static inline void clear_screen(void) {
    vim_init();
    if (vim__vt_ok) {
        printf("\033[2J\033[H");
        fflush(stdout);
    } else {
        system("cls");
    }
}

static inline void move_cursor(int row, int col) {
    vim_init();
    fflush(stdout);
    if (vim__vt_ok) {
        printf("\033[%d;%dH", row, col);
        fflush(stdout);
    } else {
        COORD pos;
        pos.X = (SHORT)(col - 1);
        pos.Y = (SHORT)(row - 1);
        SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), pos);
    }
}

static inline int read_key(void) {
    vim_init();
    if (_isatty(_fileno(stdin))) {
        int ch = _getch();
        if (ch == 3) exit(130);                      /* Ctrl-C */
        if (ch == 0 || ch == 0xE0) {                 /* special key prefix */
            switch (_getch()) {
                case 72: return VIM_KEY_UP;
                case 80: return VIM_KEY_DOWN;
                case 75: return VIM_KEY_LEFT;
                case 77: return VIM_KEY_RIGHT;
                case 71: return VIM_KEY_HOME;
                case 79: return VIM_KEY_END;
                case 83: return VIM_KEY_DELETE;
                default: return VIM_KEY_UNKNOWN;
            }
        }
        return vim__normalize(ch);
    } else {                                         /* piped input */
        int c = getchar();
        if (c == '\r') {                             /* treat \r\n as one Enter */
            int n = getchar();
            if (n != '\n' && n != EOF) ungetc(n, stdin);
        }
        return vim__normalize(c);
    }
}

static inline char *vim__fgets_cooked(char *buf, size_t size) {
    return fgets(buf, (int)size, stdin);
}

/* ===================================================================== */
#else  /* Linux / macOS */
/* ===================================================================== */

#include <signal.h>
#include <termios.h>
#include <unistd.h>

static struct termios vim__orig;      /* terminal settings before we changed them */
static int vim__ready = 0;
static int vim__is_tty = 0;
static int vim__restore_on_exit = 0;

static inline void vim__restore(void) {
    if (vim__restore_on_exit) tcsetattr(STDIN_FILENO, TCSANOW, &vim__orig);
}

static inline void vim__on_signal(int sig) {
    vim__restore();
    signal(sig, SIG_DFL);
    raise(sig);
}

static inline void vim_init(void) {
    static const int sigs[] = { SIGINT, SIGTERM, SIGSEGV, SIGABRT, SIGFPE, SIGILL };
    struct termios t;
    size_t i;

    if (vim__ready) return;
    vim__ready = 1;
    vim__is_tty = isatty(STDIN_FILENO);
    if (!vim__is_tty) return;
    if (tcgetattr(STDIN_FILENO, &t) != 0) { vim__is_tty = 0; return; }
    /* Raw mode already on (set from another .c file): nothing more to do. */
    if (!(t.c_lflag & ICANON)) return;

    vim__orig = t;
    t.c_lflag &= (tcflag_t)~(ICANON | ECHO);
    t.c_iflag &= (tcflag_t)~IXON;                    /* Ctrl-S / Ctrl-Q are plain keys */
    t.c_cc[VMIN] = 1;
    t.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &t);
    vim__restore_on_exit = 1;
    atexit(vim__restore);
    for (i = 0; i < sizeof sigs / sizeof sigs[0]; i++) {
        /* Only take over signals nobody else handles (keeps sanitizers working). */
        void (*old)(int) = signal(sigs[i], vim__on_signal);
        if (old != SIG_DFL) signal(sigs[i], old);
    }
}

static inline void clear_screen(void) {
    printf("\033[2J\033[H");
    fflush(stdout);
}

static inline void move_cursor(int row, int col) {
    printf("\033[%d;%dH", row, col);
    fflush(stdout);
}

/* Called right after an Esc byte on a real terminal. Distinguishes the Esc
 * key from escape sequences such as the arrow keys (Esc [ A). */
static inline int vim__read_escape(void) {
    struct termios t, quick;
    int c, result = VIM_KEY_ESC;

    if (tcgetattr(STDIN_FILENO, &t) != 0) return VIM_KEY_ESC;
    quick = t;
    quick.c_cc[VMIN] = 0;                            /* wait at most 0.1 s per byte */
    quick.c_cc[VTIME] = 1;
    tcsetattr(STDIN_FILENO, TCSANOW, &quick);

    c = getchar();
    if (c == EOF) {
        clearerr(stdin);                             /* timeout: it was a lone Esc */
    } else if (c != '[' && c != 'O') {
        ungetc(c, stdin);                            /* Esc followed by a normal key */
    } else {
        int arg = 0, in_first = 1, fin;
        for (;;) {
            fin = getchar();
            if (fin == EOF) { clearerr(stdin); result = VIM_KEY_UNKNOWN; break; }
            if (fin >= '0' && fin <= '9') {
                if (in_first) arg = arg * 10 + (fin - '0');
            } else if (fin >= 0x20 && fin <= 0x3F) {
                in_first = 0;                        /* ';' and other parameter bytes */
            } else {
                switch (fin) {
                    case 'A': result = VIM_KEY_UP;    break;
                    case 'B': result = VIM_KEY_DOWN;  break;
                    case 'C': result = VIM_KEY_RIGHT; break;
                    case 'D': result = VIM_KEY_LEFT;  break;
                    case 'H': result = VIM_KEY_HOME;  break;
                    case 'F': result = VIM_KEY_END;   break;
                    case '~':
                        result = (arg == 1 || arg == 7) ? VIM_KEY_HOME
                               : (arg == 4 || arg == 8) ? VIM_KEY_END
                               : (arg == 3)             ? VIM_KEY_DELETE
                               :                          VIM_KEY_UNKNOWN;
                        break;
                    default:  result = VIM_KEY_UNKNOWN; break;
                }
                break;
            }
        }
    }
    tcsetattr(STDIN_FILENO, TCSANOW, &t);
    return result;
}

static inline int read_key(void) {
    int c;
    vim_init();
    c = getchar();
    if (c == EOF) return VIM_KEY_EOF;
    if (!vim__is_tty) {                              /* piped input: no interpretation */
        if (c == '\r') {                             /* treat \r\n as one Enter */
            int n = getchar();
            if (n != '\n' && n != EOF) ungetc(n, stdin);
        }
        return vim__normalize(c);
    }
    if (c == 27) return vim__read_escape();
    return vim__normalize(c);
}

static inline char *vim__fgets_cooked(char *buf, size_t size) {
    struct termios t, cooked;
    char *r;
    int have = vim__is_tty && tcgetattr(STDIN_FILENO, &t) == 0;
    if (have) {
        cooked = t;
        cooked.c_lflag |= (ICANON | ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &cooked);
    }
    r = fgets(buf, (int)size, stdin);
    if (have) tcsetattr(STDIN_FILENO, TCSANOW, &t);
    return r;
}

#endif /* platform */

/* ===================================================================== */
/* Shared by all platforms                                               */
/* ===================================================================== */

static inline int vim_read_line(char *buf, size_t size) {
    size_t n;
    vim_init();
    if (buf == NULL || size == 0) return -1;
    buf[0] = '\0';
    if (vim__fgets_cooked(buf, size) == NULL) { buf[0] = '\0'; return -1; }
    n = strcspn(buf, "\r\n");
    if (buf[n] == '\0' && n == size - 1) {           /* line too long: drop the rest */
        int c;
        while ((c = getchar()) != '\n' && c != EOF) { }
    }
    buf[n] = '\0';
    return 0;
}

#endif /* VIM_IO_H */
