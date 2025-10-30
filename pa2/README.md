# PA2: Mini Shell

## Overview
Two stages: (1) implement six GNU coreutils-like programs; (2) extend a Bash-like shell with pipelines, redirection, job control, signals, and built-ins.

## Grade
5/100

## Objective
Practice robust CLI parsing, I/O, processes, signals, and terminal/job control while matching specified behavior and error messages.

## Tasks
### Part 1 — Executables (prefix all with `pa2_`)
- Implement: `head`, `tail`, `cat`, `cp`, `mv`, `rm`; place sources in `pa2/executable_src`, build to `pa2/bin`.
- Use `getopt_long`/`argp` as needed; honor input-from-stdin semantics when `[FILE]` omitted; follow simplified error text rules.
- Follow API guidance (e.g., `rename()` for `mv`, `unlink()` for `rm`).

### Part 2 — Shell
- **Grammar (EBNF)**: pipelines, redirection `<, >, >>`, executables (`pa2_*`), built-ins `cd`, `pwd`, `exit`, `fg`, `bg`, `jobs`; background `&`.
- **Behavior**: unknown commands → `COMMAND: command not found`; input length ≤ 200 bytes; lex/parse before exec.
- **Pipelines**: create processes concurrently; exit status = last command.
- **Redirection**: `<`, `>`, `>>`; print `SHELL_NAME: pathname: strerror(errno)` on file errors.
- **Job control**: foreground/background groups, `tcsetpgrp()` usage, `SIGCHLD` handling; `fg/bg/jobs` semantics as specified.
- **Built-ins details**: `pwd`/`cd`/`exit` synopsis and error behavior.