# Custom POSIX Linux Shell in C

A lightweight **Unix/Linux command-line shell** implemented in **C** demonstrating core operating-system primitives: process spawning (`fork`/`exec`/`wait`), built-in commands, command history, pipes, I/O redirection, and signal handling.

## Features
- **Process Execution:** Spawns and waits on external commands via `fork()` / `execvp()` / `wait()`.
- **Built-in Commands & History:** Internal shell utilities (`cd`, `exit`, `history`, etc.) backed by an in-memory history buffer.
- **I/O Redirection:** File descriptor redirection (`>`, `<`) using `open()` and `dup2()`.
- **Pipelines (IPC):** Connects stdout of one process to stdin of the next via `pipe()`.
- **Signal Handling:** Graceful handling of interactive interrupts (`SIGINT` / `Ctrl+C`).
- **Build Automation:** Ready-to-use `Makefile` for clean compilation.

## Build & Run (Linux / WSL)
```bash
make
./myShell
```

## Team & Attribution
Developed as a **collaborative systems programming project**.
- **Ahmed Yakout** — Technical lead & project supervision, architecture review, and integration oversight.
- Built collaboratively with the development team covering built-ins, process management, redirection, piping, signal handling, and testing.
