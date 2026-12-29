#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h> // for fork(), exec()
#include <sys/wait.h>  // for wait()
#include <fcntl.h> // for open()
#include <signal.h>

#define max_input 1000
#define max_history 100

char history[max_history][max_input];
int history_count = 0;

// function to print prompt
void print_prompt(){
    printf("myShell> ");
}

// function to read input
void read_input(char *input){
    if (fgets(input, max_input, stdin) == NULL) {
        printf("\nExiting myShell\n");
        exit(0);
    }
    input[strcspn(input, "\n")] = 0;
}

// Signal handler for SIGINT (Ctrl+C)
void handle_sigint(int sig) {
    (void)sig;
    printf("\n");
    fflush(stdout);
}
void add_to_history(char *input) {
    if (history_count < max_history) {
        strcpy(history[history_count], input);
    } else {
        for (int i = 1; i < max_history; i++) {
            strcpy(history[i - 1], history[i]);
        }
        strcpy(history[max_history - 1], input);
    }
    history_count++;
}
void print_history() {
    int limit = (history_count < max_history) ? history_count : max_history;

    for (int i = 0; i < limit; i++) {
        printf("%d: %s\n", i + 1, history[i]);
    }
}
int main() {
    char input[max_input];

// Set up the signal handler for the shell
    signal(SIGINT, handle_sigint);
    signal(SIGCHLD, SIG_IGN);

    while(1){
        print_prompt();
        read_input(input);

        if (strlen(input) == 0) continue;

        add_to_history(input);

        // Exit condition
        if(strcmp(input, "exit") == 0){
            printf("Exiting myShell\n");
            break;
        }

// === PIPE HANDLING (task 5) ===
char *pipe_pos = strchr(input, '|');

if (pipe_pos != NULL) {
    *pipe_pos = '\0'; // split into two commands
    char *left_cmd = input;
    char *right_cmd = pipe_pos + 1;

    int fd[2];
    if (pipe(fd) == -1) {
        perror("pipe failed");
        continue;
    }

    pid_t pid1 = fork();
    if (pid1 < 0) {
        perror("fork failed");
        continue;
    }

    if (pid1 == 0) {
    signal(SIGINT, SIG_DFL); 

        // First child (left command)
        dup2(fd[1], STDOUT_FILENO); // write to pipe
        close(fd[0]);
        close(fd[1]);

        char *args1[100];
        int i = 0;

        char *token = strtok(left_cmd, " ");
        while (token != NULL) {
            args1[i++] = token;
            token = strtok(NULL, " ");
        }
        args1[i] = NULL;

        execvp(args1[0], args1);
        perror("exec failed");
        exit(1);
    }

    pid_t pid2 = fork();
    if (pid2 < 0) {
        perror("fork failed");
        waitpid(pid1, NULL, 0);
        continue;
    }

    if (pid2 == 0) {
        signal(SIGINT, SIG_DFL);

        // Second child (right command)
        dup2(fd[0], STDIN_FILENO); // read from pipe
        close(fd[1]);
        close(fd[0]);

        char *args2[100];
        int i = 0;

        char *token = strtok(right_cmd, " ");
        while (token != NULL) {
            args2[i++] = token;
            token = strtok(NULL, " ");
        }
        args2[i] = NULL;

        execvp(args2[0], args2);
        perror("exec failed");
        exit(1);
    }

    // Parent closes pipe
    close(fd[0]);
    close(fd[1]);

    // Wait for both children
    waitpid(pid1, NULL, 0);
    waitpid(pid2, NULL, 0);

    continue; // skip normal execution
}

        // Parsing input into tokens
        char *args[100];
        int i = 0;
        int background = 0;
        char *input_file = NULL;
        char *output_file = NULL;

        // Split input by spaces and check for special characters (&, <, >)
        char *token = strtok(input, " ");
        while(token != NULL){
            if (strcmp(token, "&") == 0) {
                background = 1; // Mark as background process
            } else if (strcmp(token, ">") == 0) {
                token = strtok(NULL, " ");
                output_file = token; // Get output file name
            } else if (strcmp(token, "<") == 0) {
                token = strtok(NULL, " ");
                input_file = token; // Get input file name
            } else {
                args[i++] = token;
            }
            token = strtok(NULL, " ");
        }
        args[i] = NULL;

        if (args[0] == NULL) continue;

        // built in command: cd
        if(strcmp(args[0], "cd") == 0){
            if(args[1] == NULL){
                printf("missing argument for cd\n");
            } else {
                if(chdir(args[1]) != 0){
                    perror("cd failed");
                }
            }
            continue;
        }

        // built in command: pwd
        if(strcmp(args[0], "pwd") == 0){
            char cwd[1024];
            if(getcwd(cwd, sizeof(cwd)) != NULL){
                printf("%s\n", cwd);
            } else {
                perror("pwd failed");
            }
            continue;
        }

        // built in command: history
        if(strcmp(args[0], "history") == 0){
            print_history();
            continue;
        }

        // Create a child process
        pid_t pid = fork();
        if(pid < 0){
            perror("Fork failed");
            continue;
        } 
        
        else if(pid == 0){
            signal(SIGINT, SIG_DFL);
            // child process

            // Handle Input Redirection (<)
            if (input_file) {
                int fd = open(input_file, O_RDONLY);
                if (fd < 0) { perror("Input redirection failed"); exit(1); }
                dup2(fd, STDIN_FILENO);
                close(fd);
            }
            // Handle Output Redirection (>)
            if (output_file) {
                int fd = open(output_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                if (fd < 0) { perror("Output redirection failed"); exit(1); }
                dup2(fd, STDOUT_FILENO);
                close(fd);
            }

            if(execvp(args[0], args) < 0){
                perror("command failed");
                exit(1);
            }
        } else {
            // parent process
            if (!background) {
                waitpid(pid, NULL, 0); // Wait for foreground process
            } else {
                printf("[Process running in background with PID]: %d\n", pid);
            }
        }

    }
    return 0;
}

