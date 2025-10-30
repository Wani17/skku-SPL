CC = gcc
CFLAGS = -Wall

EXECUTABLE_SRCS = executable_src/pa2_head.c executable_src/pa2_tail.c executable_src/pa2_cat.c executable_src/pa2_cp.c executable_src/pa2_mv.c executable_src/pa2_rm.c
SHELL_SRCS = shell_src/pa2.c

OBJS = $(EXECUTABLE_SRCS:executable_src/%.c=bin/%) $(SHELL_SRCS:shell_src/%.c=bin/%)

all: $(OBJS)

bin/%: executable_src/%.c
	@mkdir -p bin
	$(CC) $(CFLAGS) $< -o $@

bin/%: shell_src/%.c
	@mkdir -p bin
	$(CC) $(CFLAGS) $< -o $@

clean:
	rm -rf bin
