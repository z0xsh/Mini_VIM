CC = gcc

# Common warnings: catches the most frequent mistakes :
# Using a variable before giving it an initial value
#Declaring a variable and never using it
# Missing a return statement in a non-void function
#Mismatched format specifiers in printf/scanf
#  Writing '=' instead of '==' inside an if condition
#  Missing enum cases in a switch statement
#  Calling a function before declaring it (missing header/prototype)

CFLAGS  = -Wall

# Extra warnings not enabled by -Wall :
#  Comparing a signed value (can be negative) with an unsigned one 
#  Function parameters declared but never used
#  Missing fields when initializing a struct
#  Missing break between switch cases (fallthrough)

CFLAGS += -Wextra

# Enforce the C11 standard so the whole team builds under the same rules
CFLAGS += -std=c11

#Save debug symbols -file names and line numbers- to locate crashes accurately
CFLAGS += -g

# Search for header files in the root folder (to find vim_io.h)
CFLAGS += -I.

# Search for header files inside the src folder
CFLAGS += -Isrc
 

# Enable two runtime checkers:
# - address: catches out-of-bounds access, use-after-free, and memory leaks
# - undefined: catches division by zero, integer overflow, and null dereferences
ASAN_FLAGS  = -fsanitize=address,undefined

# Keep frame pointers so error reports print the full function call stack
ASAN_FLAGS += -fno-omit-frame-pointer

TARGET = minivim
ASAN_TARGET = minivim_asan

SRCS = src/main.c \
       src/editor.c \
       src/display.c \
       src/input.c \
       src/buffer.c \
       src/file_io.c \
       src/undo.c \
       src/command.c

OBJS = src/main.o \
       src/editor.o \
       src/display.o \
       src/input.o \
       src/buffer.o \
       src/file_io.o \
       src/undo.o \
       src/command.o

HEADERS = vim_io.h \
          src/editor.h \
          src/display.h \
          src/input.h \
          src/buffer.h \
          src/file_io.h \
          src/undo.h \
          src/command.h

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(TARGET)

src/%.o: src/%.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

asan:
	$(CC) $(CFLAGS) $(ASAN_FLAGS) $(SRCS) -o $(ASAN_TARGET)

clean:
	rm -f $(OBJS) $(TARGET) $(TARGET).exe $(ASAN_TARGET) $(ASAN_TARGET).exe

.PHONY: all asan clean
