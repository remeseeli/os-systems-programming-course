#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

// We use a singly linked list as a stack here, so text automatically comes out as reversed
typedef struct Node {
    char *text;
    size_t length;
    struct Node *next;
} Node;

// Frees all nodes and their dynamically allocated line buffers
static void free_lines(Node *head) {
    while (head != NULL) {
        Node *next = head->next;
        free(head->text);
        free(head);
        head = next;
    }
}

// Checks if the two files are the same
static int is_same_file(const char *path1, const char *path2) {
    // Quick check for identical path strings
    if (strcmp(path1, path2) == 0) {
        return 1;
    }

    // Compare device and inode numbers to catch hardlinks, symlinks, and relative paths
    struct stat st1;
    struct stat st2;
    if (stat(path1, &st1) == 0 && stat(path2, &st2) == 0) {
        if (st1.st_dev == st2.st_dev && st1.st_ino == st2.st_ino) {
            return 1;
        }
    }

    return 0;
}

// Reads all lines from in into the linked-list stack, uses getline() for dynamic memory allocation.
static int read_lines(FILE *in, Node **head_out) {
    Node *head = NULL;
    while(1) {
        // Reset buffer so getline() allocates a separate buffer for each line
        char *line = NULL;
        size_t cap = 0;
        errno = 0;

        // getline() returns -1 on EOF or error, free any buffer it allocated
        ssize_t nread = getline(&line, &cap, in);
        if (nread == -1) {
            free(line);
            if (ferror(in)) {
                if (errno == ENOMEM) {
                    fprintf(stderr, "malloc failed\n");
                } else {
                    fprintf(stderr, "error: failed to read input\n");
                }
                free_lines(head);
                return -1;
            }
            // Reached EOF cleanly
            break;
        }

        // Allocate a new node and push it onto the head of the stack
        Node *node = malloc(sizeof(Node));
        if (node == NULL) {
            free(line);
            free_lines(head);
            fprintf(stderr, "malloc failed\n");
            return -1;
        }
        node->text = line;
        node->length = (size_t)nread;
        node->next = head;
        head = node;
    }
    *head_out = head;
    return 0;
}


// Writes all lines in the stack to out, ensures a newline is emitted if the last line was missing it
static void write_lines(FILE *out, const Node *head) {
    for (const Node *curr = head; curr != NULL; curr = curr->next) {
        fprintf(out, "%s", curr->text);
        // Add a newline if the line didn't end with one so lines don't merge
        if (curr->length > 0 && curr->text[curr->length - 1] != '\n') {
            fprintf(out, "\n");
        }
    }
}

int main(int argc, char *argv[]) {
    // Allow at most two arguments: input and output file
    if (argc > 3) {
        fprintf(stderr, "usage: reverse <input> <output>\n");
        exit(1);
    }

    // Default to stdin and stdout when no file arguments are given
    FILE *in = stdin;
    FILE *out = stdout;

    // Open input file if provided
    if (argc >= 2) {
        in = fopen(argv[1], "r");
        if (in == NULL) {
            fprintf(stderr, "error: cannot open file '%s'\n", argv[1]);
            exit(1);
        }
    }

    // Validate and open output file if provided
    if (argc == 3) {
        // Check before fopen("w") so the input file is never truncated
        if (is_same_file(argv[1], argv[2])) {
            fclose(in);
            fprintf(stderr, "Input and output file must differ\n");
            exit(1);
        }

        out = fopen(argv[2], "w");
        if (out == NULL) {
            fclose(in);
            fprintf(stderr, "error: cannot open file '%s'\n", argv[2]);
            exit(1);
        }
    }

    // Read input into reversed linked list
    Node *head = NULL;
    if (read_lines(in, &head) != 0) {
        if (in != stdin) {
            fclose(in);
        }
        if (out != stdout) {
            fclose(out);
        }
        exit(1);
    }

    // Output reversed lines
    write_lines(out, head);

    // Release all allocated resources
    free_lines(head);
    if (in != stdin) {
        fclose(in);
    }
    if (out != stdout) {
        fclose(out);
    }
    return 0;
}
