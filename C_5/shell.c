// src/shell.c - mysh Shell Implementation
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <dirent.h>
#include <errno.h>

#define MAX_TOKENS 64
#define BUF_SZ 4096

static void trim_newline(char *s){
    size_t n = strlen(s);
    if(n && s[n-1] == '\n') s[n-1] = '\0';
}

static int tokenize(char *line, char *argv[], int max_tokens){
    int count = 0;
    char *tok = strtok(line, " \t");
    while(tok && count < max_tokens-1){
        argv[count++] = tok;
        tok = strtok(NULL, " \t");
    }
    argv[count] = NULL;
    return count;
}

/* ---------- Process Management: run (IMPROVED) ---------- */
static int cmd_run(char *argv[]){
    // Usage: run <program> [args...]
    if(!argv[1]){
        fprintf(stderr, "Usage: run <program> [args...]\n");
        return -1;
    }
    
    printf("Running: %s", argv[1]);
    for(int i = 2; argv[i]; i++) {
        printf(" %s", argv[i]);
    }
    printf("\n");
    fflush(stdout);
    
    pid_t pid = fork();
    if(pid < 0){ 
        perror("fork failed"); 
        return -1; 
    }
    
    if(pid == 0){
        // Child process
        // Try to execute the program
        execvp(argv[1], &argv[1]);
        
        // If execvp returns, it failed
        fprintf(stderr, "mysh: failed to execute '%s': %s\n", argv[1], strerror(errno));
        _exit(127);
    }
    
    // Parent process - wait for child
    int status = 0;
    pid_t wait_result = waitpid(pid, &status, 0);
    
    if(wait_result < 0) {
        perror("waitpid failed");
        return -1;
    }
    
    // Check how the child process terminated
    if(WIFEXITED(status)) {
        int exit_code = WEXITSTATUS(status);
        if(exit_code != 0) {
            printf("Process exited with code: %d\n", exit_code);
        }
        return exit_code;
    } else if(WIFSIGNALED(status)) {
        int signal = WTERMSIG(status);
        printf("Process terminated by signal: %d\n", signal);
        return -1;
    }
    
    return 0;
}

/* ---------- File ops ---------- */
static int cmd_create(char *argv[]){
    // Usage: create <file>
    if(!argv[1]){ fprintf(stderr, "Usage: create <file>\n"); return -1; }
    int fd = creat(argv[1], 0644);
    if(fd < 0){ perror("creat"); return -1; }
    close(fd);
    printf("Created: %s\n", argv[1]);
    return 0;
}

static int cmd_delete(char *argv[]){
    // Usage: delete <file>
    if(!argv[1]){ fprintf(stderr, "Usage: delete <file>\n"); return -1; }
    if(unlink(argv[1]) < 0){ perror("unlink"); return -1; }
    printf("Deleted: %s\n", argv[1]);
    return 0;
}

static int cmd_rename(char *argv[]){
    // Usage: rename <old> <new>
    if(!argv[1] || !argv[2]){ fprintf(stderr, "Usage: rename <old> <new>\n"); return -1; }
    if(rename(argv[1], argv[2]) < 0){ perror("rename"); return -1; }
    printf("Renamed: %s -> %s\n", argv[1], argv[2]);
    return 0;
}

static int cmd_copy(char *argv[]){
    // Usage: copy <src> <dst>
    if(!argv[1] || !argv[2]){ fprintf(stderr, "Usage: copy <src> <dst>\n"); return -1; }
    int in = open(argv[1], O_RDONLY);
    if(in < 0){ perror("open src"); return -1; }
    int out = open(argv[2], O_WRONLY|O_CREAT|O_TRUNC, 0644);
    if(out < 0){ perror("open dst"); close(in); return -1; }
    char buf[BUF_SZ];
    ssize_t r;
    while((r = read(in, buf, sizeof(buf))) > 0){
        ssize_t off = 0;
        while(off < r){
            ssize_t w = write(out, buf + off, r - off);
            if(w < 0){ perror("write"); close(in); close(out); return -1; }
            off += w;
        }
    }
    if(r < 0) perror("read");
    close(in); close(out);
    if(r < 0) return -1;
    printf("Copied: %s -> %s\n", argv[1], argv[2]);
    return 0;
}

/* ---------- Directory ops ---------- */
static int cmd_mkdir(char *argv[]){
    // Usage: mkdir <dir>
    if(!argv[1]){ fprintf(stderr, "Usage: mkdir <dir>\n"); return -1; }
    if(mkdir(argv[1], 0755) < 0){ perror("mkdir"); return -1; }
    printf("Directory created: %s\n", argv[1]);
    return 0;
}

static int cmd_rmdir_(char *argv[]){
    // Usage: rmdir <dir>
    if(!argv[1]){ fprintf(stderr, "Usage: rmdir <dir>\n"); return -1; }
    if(rmdir(argv[1]) < 0){ perror("rmdir"); return -1; }
    printf("Directory removed: %s\n", argv[1]);
    return 0;
}

static int cmd_list(char *argv[]){
    // Usage: list [dir]
    const char *path = argv[1] ? argv[1] : ".";
    DIR *d = opendir(path);
    if(!d){ perror("opendir"); return -1; }
    struct dirent *de;
    while((de = readdir(d))){
        if(strcmp(de->d_name, ".") && strcmp(de->d_name, ".."))
            printf("%s\n", de->d_name);
    }
    closedir(d);
    return 0;
}

/* ---------- Permissions ---------- */
static void print_mode(mode_t m){
    char s[11] = "----------";
    if(S_ISDIR(m)) s[0] = 'd';
    if(m & S_IRUSR) s[1] = 'r';
    if(m & S_IWUSR) s[2] = 'w';
    if(m & S_IXUSR) s[3] = 'x';
    if(m & S_IRGRP) s[4] = 'r';
    if(m & S_IWGRP) s[5] = 'w';
    if(m & S_IXGRP) s[6] = 'x';
    if(m & S_IROTH) s[7] = 'r';
    if(m & S_IWOTH) s[8] = 'w';
    if(m & S_IXOTH) s[9] = 'x';
    printf("%s (%04o)\n", s, m & 07777);
}

static int cmd_perm(char *argv[]){
    // Usage: perm <path>
    if(!argv[1]){ fprintf(stderr, "Usage: perm <path>\n"); return -1; }
    struct stat st;
    if(stat(argv[1], &st) < 0){ perror("stat"); return -1; }
    print_mode(st.st_mode);
    return 0;
}

static int cmd_chmod_(char *argv[]){
    // Usage: chmod <path> <octal e.g., 0755>
    if(!argv[1] || !argv[2]){
        fprintf(stderr, "Usage: chmod <path> <octal>\n"); return -1;
    }
    char *end = NULL;
    long mode = strtol(argv[2], &end, 8);
    if(end == argv[2] || mode < 0 || mode > 07777){
        fprintf(stderr, "Invalid mode: %s (use octal like 0644)\n", argv[2]);
        return -1;
    }
    if(chmod(argv[1], (mode_t)mode) < 0){ perror("chmod"); return -1; }
    printf("Permissions updated: %s -> %04lo\n", argv[1], mode);
    return 0;
}

/* ---------- Built-ins ---------- */
static int cmd_cd(char *argv[]){
    // Usage: cd <dir>
    const char *path = argv[1] ? argv[1] : getenv("HOME");
    if(!path){ fprintf(stderr, "cd: no path\n"); return -1; }
    if(chdir(path) < 0){ perror("cd"); return -1; }
    return 0;
}

static int cmd_pwd(char *argv[]){
    (void)argv; // Suppress unused parameter warning
    char cwd[1024];
    if(getcwd(cwd, sizeof(cwd))) {
        printf("%s\n", cwd);
        return 0;
    } else {
        perror("getcwd");
        return -1;
    }
}

static void help(){
    puts("mysh Shell Commands:");
    puts("  run <prog> [args...]        - run external program and wait");
    puts("  create <file>               - create empty file");
    puts("  delete <file>               - delete file");
    puts("  rename <old> <new>          - rename file/dir");
    puts("  copy <src> <dst>            - copy file");
    puts("  mkdir <dir>                 - make directory");
    puts("  rmdir <dir>                 - remove empty directory");
    puts("  list [dir]                  - list directory contents");
    puts("  perm <path>                 - show file permissions");
    puts("  chmod <path> <octal>        - change permissions (e.g., 0755)");
    puts("  cd [dir]                    - change directory");
    puts("  help                        - show this help");
    puts("  exit                        - quit shell");
}

int main(void){
    char *line = NULL;
    size_t cap = 0;
    
    printf("mysh Shell v1.1 - Custom OS Shell\n");
    printf("Type 'help' for available commands\n");
    printf("Current directory: ");
    cmd_pwd(NULL);
    printf("\n");
    
    for(;;){
        printf("mysh> ");
        fflush(stdout);
        
        ssize_t n = getline(&line, &cap, stdin);
        if(n < 0) { 
            printf("\nGoodbye!\n");
            break; 
        }
        
        trim_newline(line);
        if(line[0] == '\0') continue;

        char *argv[MAX_TOKENS];
        int argc = tokenize(line, argv, MAX_TOKENS);
        if(argc == 0) continue;

        // Command dispatch
        if(strcmp(argv[0], "exit") == 0) {
            printf("Goodbye!\n");
            break;
        }
        else if(strcmp(argv[0], "help") == 0) help();
        else if(strcmp(argv[0], "cd") == 0) cmd_cd(argv);
        else if(strcmp(argv[0], "run") == 0) cmd_run(argv);
        else if(strcmp(argv[0], "create") == 0) cmd_create(argv);
        else if(strcmp(argv[0], "delete") == 0) cmd_delete(argv);
        else if(strcmp(argv[0], "rename") == 0) cmd_rename(argv);
        else if(strcmp(argv[0], "copy") == 0) cmd_copy(argv);
        else if(strcmp(argv[0], "mkdir") == 0) cmd_mkdir(argv);
        else if(strcmp(argv[0], "rmdir") == 0) cmd_rmdir_(argv);
        else if(strcmp(argv[0], "list") == 0) cmd_list(argv);
        else if(strcmp(argv[0], "perm") == 0) cmd_perm(argv);
        else if(strcmp(argv[0], "chmod") == 0) cmd_chmod_(argv);
        else {
            fprintf(stderr, "mysh: command not found: %s\n", argv[0]);
            fprintf(stderr, "Type 'help' to see available commands\n");
            fprintf(stderr, "To run system commands, use: run %s\n", argv[0]);
        }
    }
    
    free(line);
    return 0;
}






