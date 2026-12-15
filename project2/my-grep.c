#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Searches a stream line by line and prints lines containing term
static void grep_stream(FILE *fp, const char *term) {
    char *line = NULL;
    size_t cap = 0;

    // Use getline() so arbitrarily long lines are handled safely
    while (getline(&line, &cap, fp) != -1) {
        if (strstr(line, term) != NULL) {
            printf("%s", line);
        }
    }

    free(line);
}

int main(int argc, char *argv[]) {
    // Require at least a search term
    if (argc < 2) {
        printf("my-grep: searchterm [file ...]\n");
        exit(1);
    }

    const char *term = argv[1];

    // Read from stdin when no files are specified
    if (argc == 2) {
        grep_stream(stdin, term);
        return 0;
    }

    // Search each input file in order
    for (int i = 2; i < argc; i++) {
        FILE *fp = fopen(argv[i], "r");
        if (fp == NULL) {
            printf("my-grep: cannot open file\n");
            exit(1);
        }

        grep_stream(fp, term);
        fclose(fp);
    }

    return 0;
}
