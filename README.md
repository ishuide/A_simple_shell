<div align="center">

# 🐚 `mysh` — A Simple Shell with Process & File Management

**Operating Systems Course Project (`22AIE202`) — Group 5**

[![Language](https://img.shields.io/badge/Language-C%20(POSIX)-A8B9CC?style=for-the-badge&logo=c&logoColor=black)](https://en.cppreference.com/w/c)
[![Platform](https://img.shields.io/badge/Platform-Linux%20%7C%20WSL%20%7C%20macOS-FCC624?style=for-the-badge&logo=linux&logoColor=black)](#quick-start)
[![Course](https://img.shields.io/badge/Course-22AIE202%20OS-1E88E5?style=for-the-badge)](#-project-overview)
[![Status](https://img.shields.io/badge/Version-v1.1-2EA44F?style=for-the-badge)](#-implemented-commands)

*A lightweight, educational POSIX command-line interpreter written in C that demonstrates core Operating System system calls—process creation (`fork`/`execvp`/`waitpid`), buffered file I/O, directory traversal, and octal permission management.*

[Overview](#-project-overview) •
[Architecture](#-architecture--repl-flow) •
[Commands](#-implemented-commands) •
[System Calls](#-system-call-deep-dive) •
[Quick Start](#-quick-start) •
[Team & Docs](#-team--documentation)

</div>

---

## 📌 Project Overview

**`mysh`** (*My Shell*, `v1.1`) is a modular C shell designed for **Course `22AIE202` (Operating Systems)**. Rather than hiding kernel interactions behind high-level abstractions, `mysh` exposes a clean Read–Evaluate–Print Loop (REPL) over direct POSIX/Linux system calls so students and developers can observe how a shell manages processes, files, directories, and permissions under the hood.

### ✨ Highlights
- **Process Execution & Monitoring**: Spawns child processes via `fork()`, replaces process images with `execvp()`, and inspects both normal exit codes (`WIFEXITED` / `WEXITSTATUS`) and signal terminations (`WIFSIGNALED` / `WTERMSIG`) via `waitpid()`.
- **Buffered File I/O**: Supports file creation, deletion, renaming, and arbitrary-size buffered copying (`4096`-byte chunks with partial-write handling).
- **Directory Management**: Create, remove, navigate (`cd`), and list directory entries (filtering `.` and `..`).
- **Unix Permission Control**: Inspects `rwxrwxrwx` mode strings and octal modes using `stat()`, and updates permissions with validated octal parsing (`0000`–`07777`) via `chmod()`.
- **Complete Academic Bundle**: Includes source code ([`shell.c`](C_5/shell.c)), full project report ([`OS Project File Group 5.pdf`](C_5/OS%20Project%20File%20Group%205.pdf)), and presentation slides ([`OS PPT Group 5.pptx`](C_5/OS%20PPT%20Group%205.pptx)).

---

## 🗂️ Repository Structure

```text
OS/
├── README.md                            # Project documentation (you are here)
├── .gitignore                           # Excludes compiled binaries & temporary Office/IDE files
└── C_5/
    ├── shell.c                          # mysh v1.1 POSIX C implementation (309 lines)
    ├── OS Project File Group 5.pdf      # Comprehensive 9-page Operating Systems report
    └── OS PPT Group 5.pptx              # Group 5 project presentation deck
```

---

## 🏗️ Architecture & REPL Flow

`mysh` separates input parsing, command routing, and kernel interaction into a linear REPL pipeline:

```mermaid
flowchart TD
    A["Startup Banner & Print CWD (getcwd)"] --> B["Display Prompt: mysh>"]
    B --> C["Read Input Line (getline)"]
    C -->|EOF / Ctrl+D| D["Print Goodbye & Free Buffer"]
    C -->|Input Line| E["trim_newline() & tokenize() (MAX_TOKENS = 64)"]
    E -->|Empty| B
    E --> F{"Command Dispatch"}
    F -->|exit| D
    F -->|help| G["Print Built-in Command Reference"]
    F -->|run| H["fork() -> execvp() -> waitpid()"]
    F -->|create / delete / rename / copy| I["File Syscalls (creat, unlink, rename, open/read/write)"]
    F -->|mkdir / rmdir / list / cd| J["Directory Syscalls (mkdir, rmdir, opendir/readdir, chdir)"]
    F -->|perm / chmod| K["Metadata Syscalls (stat, chmod)"]
    F -->|Unknown| L["Print Error & Hint: run <cmd>"]
    G & H & I & J & K & L --> B
```

---

## 💻 Implemented Commands

| Category | Command | Syntax | Description |
| :--- | :--- | :--- | :--- |
| **Process** | `run` | `run <prog> [args...]` | Forks a child process, runs external program via `execvp`, and waits for exit/signal status |
| **File Ops** | `create` | `create <file>` | Creates an empty file with mode `0644` |
| **File Ops** | `delete` | `delete <file>` | Removes a file using `unlink()` |
| **File Ops** | `rename` | `rename <old> <new>` | Renames or moves a file/directory |
| **File Ops** | `copy` | `copy <src> <dst>` | Copies `src` to `dst` using a `4096`-byte buffer (`0644` permissions) |
| **Directory** | `mkdir` | `mkdir <dir>` | Creates a new directory with mode `0755` |
| **Directory** | `rmdir` | `rmdir <dir>` | Removes an empty directory |
| **Directory** | `list` | `list [dir]` | Lists directory entries (defaults to `.`, hides `.` and `..`) |
| **Directory** | `cd` | `cd [dir]` | Changes working directory (defaults to `$HOME` if omitted) |
| **Permissions** | `perm` | `perm <path>` | Displays symbolic (`drwxr-xr-x`) and 4-digit octal permissions |
| **Permissions** | `chmod` | `chmod <path> <octal>` | Updates file/directory permissions (validated octal `0`–`07777`) |
| **System** | `help` | `help` | Displays all available `mysh` commands |
| **System** | `exit` | `exit` | Frees input buffer and exits `mysh` cleanly |

> **Note:** On startup, `mysh` also invokes `cmd_pwd()` internally to display the initial working directory.

---

## 🔬 System Call Deep Dive

<details>
<summary><b>⚙️ Inspect Implementation Details & POSIX System Calls (Click to Expand)</b></summary>

### 1. Input Buffer & Tokenization
- **`getline(&line, &cap, stdin)`**: Dynamically allocates and grows the input buffer regardless of command line length.
- **`tokenize(line, argv, MAX_TOKENS)`**: Splits whitespace-delimited (`" \t"`) arguments up to `MAX_TOKENS = 64` and `NULL`-terminates `argv`.

### 2. Process Lifecycle (`cmd_run`)
- Calls `fork()` to duplicate the shell process.
- Child calls `execvp(argv[1], &argv[1])`; on failure, prints `strerror(errno)` and terminates immediately with `_exit(127)` (avoiding parent stdio buffer duplication).
- Parent blocks on `waitpid(pid, &status, 0)` and reports non-zero exit codes via `WIFEXITED`/`WEXITSTATUS` or terminating signals via `WIFSIGNALED`/`WTERMSIG`.

### 3. Reliable Buffered Copy (`cmd_copy`)
- Opens source with `O_RDONLY` and destination with `O_WRONLY | O_CREAT | O_TRUNC` (`0644`).
- Loops `read()` into a `BUF_SZ` (`4096` bytes) buffer and handles partial `write()` calls using an inner offset loop (`off += w`) until all bytes are flushed.

### 4. Permission Formatting & Validation (`cmd_perm`, `cmd_chmod_`)
- `print_mode(mode_t m)` decodes directory flag (`S_ISDIR`) and user/group/other `rwx` bits into a 10-character POSIX string alongside `m & 07777`.
- `cmd_chmod_` parses octal strings with `strtol(argv[2], &end, 8)` and rejects out-of-range or non-numeric modes before calling `chmod()`.

</details>

---

## 🚀 Quick Start

### Prerequisites
`mysh` uses POSIX/Linux system headers (`<unistd.h>`, `<sys/wait.h>`, `<dirent.h>`, `getline()`, `fork()`), so build and run it on **Linux**, **macOS**, or **Windows via WSL**.

### 1. Clone the Repository
```bash
git clone https://github.com/ishuide/A_simple_shell.git
cd A_simple_shell
```

### 2. Compile & Run
```bash
gcc -Wall -Wextra -O2 C_5/shell.c -o mysh
./mysh
```

### 3. Try an Interactive Session

<details>
<summary><b>🖥️ Sample Interactive Walkthrough (Click to Expand)</b></summary>

```text
mysh Shell v1.1 - Custom OS Shell
Type 'help' for available commands
Current directory: /home/user/A_simple_shell

mysh> mkdir demo
Directory created: demo
mysh> create demo/notes.txt
Created: demo/notes.txt
mysh> perm demo/notes.txt
-rw-r--r-- (0644)
mysh> chmod demo/notes.txt 0755
Permissions updated: demo/notes.txt -> 0755
mysh> copy demo/notes.txt demo/backup.txt
Copied: demo/notes.txt -> demo/backup.txt
mysh> list demo
notes.txt
backup.txt
mysh> run echo Hello from mysh!
Running: echo Hello from mysh!
Hello from mysh!
mysh> exit
Goodbye!
```

</details>

---

## 👥 Team &  Documentation

Created for **Operating Systems (`22AIE202`) — Group 5** (October 2025):

| Team Member | Roll Number |
| :--- | :--- |
| **Rupanshi Sangwan** | `CB.SC.U4AIE24262` |
| **Reshwanth** | `CB.SC.U4AIE24246` |
| **Kaushik Ram** | `CB.SC.U4AIE24266` |
| **Ishwarya M.** | `CB.SC.U4AIE24220` |

### 📄 Included Project Artifacts
- **Report**: [`C_5/OS Project File Group 5.pdf`](C_5/OS%20Project%20File%20Group%205.pdf) — Covers architecture, REPL data flow, subsystem implementation, educational outcomes, and future enhancements (I/O redirection, pipelines, background jobs, command history).
- **Presentation**: [`C_5/OS PPT Group 5.pptx`](C_5/OS%20PPT%20Group%205.pptx) — Group 5 slide deck.

---

<div align="center">

Made for **Operating Systems (`22AIE202`)** • Maintained by [@ishuide](https://github.com/ishuide)

</div>
