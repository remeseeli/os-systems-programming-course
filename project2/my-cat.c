#include <stdio.h>
#include <stdlib.h>

#define BUFFER_SIZE 4096

// Reads a single file and prints its contents to stdout
static void print_file(const char *path) {
    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        printf("my-cat: cannot open file\n");
        exit(1);
    }

    char buffer[BUFFER_SIZE];
    while (fgets(buffer, sizeof(buffer), fp) != NULL) {
        printf("%s", buffer);
    }

    fclose(fp);
}

int main(int argc, char *argv[]) {
    // Exit successfully if no files are provided
    if (argc == 1) {
        return 0;
    }

    // Print each file in the order given on the command line
    for (int i = 1; i < argc; i++) {
        print_file(argv[i]);
    }

    return 0;
}
