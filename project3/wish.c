#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

// Global search path list (initialized to /bin)
static char **search_paths = NULL;
static size_t path_count = 0;

// Writes an error message directly to stderr
static void print_error(const char *msg) {
    if (write(STDERR_FILENO, msg, strlen(msg)) < 0) {
        // Ignore write error on stderr
    }
}

// Frees all currently stored search path strings
static void free_paths(void) {
    for (size_t i = 0; i < path_count; i++) {
        free(search_paths[i]);
    }
    free(search_paths);
    search_paths = NULL;
    path_count = 0;
}

// Replaces the search path with the given directory list
static int set_paths(char **dirs, size_t count) {
    char **new_paths = NULL;
    if (count > 0) {
        new_paths = malloc(count * sizeof(char *));
        if (new_paths == NULL) {
            print_error("Error: memory allocation failed\n");
            return -1;
        }
        for (size_t i = 0; i < count; i++) {
            // strdup() allocates a heap copy so the path survives after the input buffer is reused
            new_paths[i] = strdup(dirs[i]);
            if (new_paths[i] == NULL) {
                // Free any paths already copied before failing
                for (size_t j = 0; j < i; j++) {
                    free(new_paths[j]);
                }
                free(new_paths);
                print_error("Error: memory allocation failed\n");
                return -1;
            }
        }
    }

    // Only replace the old search path once all allocations succeed
    free_paths();
    search_paths = new_paths;
    path_count = count;
    return 0;
}

// Searches the configured path directories for an executable matching cmd
static char *resolve_executable(const char *cmd) {
    for (size_t i = 0; i < path_count; i++) {
        // Reserve space for <dir>/<cmd>\0
        size_t len = strlen(search_paths[i]) + 1 + strlen(cmd) + 1;
        char *full_path = malloc(len);
        if (full_path == NULL) {
            print_error("Error: memory allocation failed\n");
            return NULL;
        }

        snprintf(full_path, len, "%s/%s", search_paths[i], cmd);
        // access() with X_OK checks that the file exists and is executable
        if (access(full_path, X_OK) == 0) {
            return full_path;
        }
        free(full_path);
    }
    return NULL;
}

// Splits a string by whitespace into a dynamically allocated array
static char **tokenize(char *str, size_t *out_count) {
    size_t cap = 8;
    size_t count = 0;
    char **tokens = malloc(cap * sizeof(char *));
    if (tokens == NULL) {
        print_error("Error: memory allocation failed\n");
        return NULL;
    }

    // Use strtok_r() so nested tokenization keeps its own state in saveptr
    char *saveptr = NULL;
    char *tok = strtok_r(str, " \t\r\n", &saveptr);
    while (tok != NULL) {
        // Grow the array while leaving room for the trailing NULL required by execv()
        if (count + 1 >= cap) {
            cap *= 2;
            char **resized = realloc(tokens, cap * sizeof(char *));
            if (resized == NULL) {
                free(tokens);
                print_error("Error: memory allocation failed\n");
                return NULL;
            }
            tokens = resized;
        }
        tokens[count++] = tok;
        tok = strtok_r(NULL, " \t\r\n", &saveptr);
    }

    tokens[count] = NULL;
    *out_count = count;
    return tokens;
}

// Handles built-in commands, returns 1 if handled, 0 if not a built-in, -1 on exit
static int run_builtin(char **args, size_t arg_count) {
    if (strcmp(args[0], "exit") == 0) {
        if (arg_count != 1) {
            print_error("Error: exit does not accept arguments\n");
            return 1;
        }
        return -1;
    }

    if (strcmp(args[0], "cd") == 0) {
        if (arg_count != 2) {
            print_error("Error: cd requires exactly one argument\n");
            return 1;
        }
        // chdir() updates this shell process's working directory
        if (chdir(args[1]) != 0) {
            print_error("Error: cd failed to change directory\n");
        }
        return 1;
    }

    if (strcmp(args[0], "path") == 0) {
        // Skip args[0] ("path"); passing 0 directories clears the search path
        set_paths(args + 1, arg_count - 1);
        return 1;
    }

    return 0;
}

// Parses and launches a single command segment; returns child PID, 0 if none, -1 on exit
static pid_t execute_segment(char *segment) {
    char *outfile = NULL;
    // strchr() finds the first > operator in the segment or returns NULL
    char *redir = strchr(segment, '>');

    if (redir != NULL) {
        // Reject multiple > operators in the same command
        if (strchr(redir + 1, '>') != NULL) {
            print_error("Error: multiple redirection operators\n");
            return 0;
        }

        // Split the string in-place into the command (left) and redirection target (right)
        *redir = '\0';
        char *right = redir + 1;

        size_t right_count = 0;
        char **right_tokens = tokenize(right, &right_count);
        if (right_tokens == NULL) {
            return 0;
        }

        if (right_count == 0) {
            print_error("Error: missing output file for redirection\n");
            free(right_tokens);
            return 0;
        }
        if (right_count > 1) {
            print_error("Error: multiple output files for redirection\n");
            free(right_tokens);
            return 0;
        }

        outfile = right_tokens[0];
        free(right_tokens);
    }

    size_t arg_count = 0;
    char **args = tokenize(segment, &arg_count);
    if (args == NULL) {
        return 0;
    }

    if (arg_count == 0) {
        // Redirection without a command is a syntax erro,; plain empty segment is ignored
        if (redir != NULL) {
            print_error("Error: missing command before redirection\n");
        }
        free(args);
        return 0;
    }

    // Check if the command is a built-in
    int builtin_status = run_builtin(args, arg_count);
    if (builtin_status != 0) {
        free(args);
        return builtin_status == -1 ? -1 : 0;
    }

    // Resolve external executable using the current search path
    char *exec_path = resolve_executable(args[0]);
    if (exec_path == NULL) {
        print_error("Error: command not found in search path\n");
        free(args);
        return 0;
    }

    // fork() creates a child process: returns 0 in the child, child's PID in the parent, -1 on error
    pid_t pid = fork();
    if (pid < 0) {
        print_error("Error: failed to create child process\n");
        free(exec_path);
        free(args);
        return 0;
    }

    if (pid == 0) {
        // Redirect both stdout and stderr to the target file if specified
        if (outfile != NULL) {
            // Open write-only, create if missing (rw-r--r--), and truncate any existing file
            int fd = open(outfile, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd < 0) {
                print_error("Error: cannot open redirection file\n");
                // _exit() ends the child immediately without flushing parent stdio buffers
                _exit(1);
            }
            // Point both stdout and stderr to the opened file, then close the original descriptor
            dup2(fd, STDOUT_FILENO);
            dup2(fd, STDERR_FILENO);
            close(fd);
        }

        // execv() replaces the child process with the target program; it only returns on error
        execv(exec_path, args);
        print_error("Error: failed to execute command\n");
        _exit(1);
    }

    free(exec_path);
    free(args);
    return pid;
}

// Processes one full input line, launching &-separated commands in parallel
static int process_line(char *line) {
    size_t pid_cap = 8;
    size_t pid_count = 0;
    pid_t *pids = malloc(pid_cap * sizeof(pid_t));
    if (pids == NULL) {
        print_error("Error: memory allocation failed\n");
        return 0;
    }

    int should_exit = 0;
    // Split on & with strtok_r() so it doesn't interfere with tokenize()'s inner strtok_r()
    char *saveptr = NULL;
    char *segment = strtok_r(line, "&", &saveptr);

    while (segment != NULL) {
        pid_t pid = execute_segment(segment);
        if (pid == -1) {
            should_exit = 1;
            break;
        }
        // Record each spawned child PID so all commands on this line run concurrently
        if (pid > 0) {
            if (pid_count >= pid_cap) {
                pid_cap *= 2;
                pid_t *resized = realloc(pids, pid_cap * sizeof(pid_t));
                if (resized == NULL) {
                    print_error("Error: memory allocation failed\n");
                    break;
                }
                pids = resized;
            }
            pids[pid_count++] = pid;
        }
        segment = strtok_r(NULL, "&", &saveptr);
    }

    // waitpid() blocks until each parallel child process from this line finishes
    for (size_t i = 0; i < pid_count; i++) {
        waitpid(pids[i], NULL, 0);
    }

    free(pids);
    return should_exit;
}

int main(int argc, char *argv[]) {
    // Allow either interactive mode (0 args) or batch mode (1 arg)
    if (argc > 2) {
        print_error("Error: too many arguments (usage: wish [batch_file])\n");
        exit(1);
    }

    FILE *input = stdin;
    int interactive = 1;

    if (argc == 2) {
        input = fopen(argv[1], "r");
        if (input == NULL) {
            print_error("Error: cannot open batch file\n");
            exit(1);
        }
        interactive = 0;
    }

    // Initialize default search path to /bin
    char *default_path[] = {"/bin"};
    if (set_paths(default_path, 1) != 0) {
        if (input != stdin) {
            fclose(input);
        }
        exit(1);
    }

    char *line = NULL;
    size_t cap = 0;

    while (1) {
        if (interactive) {
            printf("wish> ");
            // Flush stdout so the prompt appears immediately even without a trailing newline
            fflush(stdout);
        }

        // getline() dynamically resizes line to support arbitrarily long input
        ssize_t nread = getline(&line, &cap, input);
        if (nread == -1) {
            // Exit cleanly on EOF
            break;
        }

        if (process_line(line)) {
            break;
        }
    }

    free(line);
    free_paths();
    if (input != stdin) {
        fclose(input);
    }
    return 0;
}
