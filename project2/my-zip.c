#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

// Writes one 5-byte RLE entry (4-byte count + 1-byte character) to stdout
static void write_run(int32_t count, char ch) {
    fwrite(&count, sizeof(int32_t), 1, stdout);
    fwrite(&ch, sizeof(char), 1, stdout);
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("my-zip: file1 [file2 ...]\n");
        exit(1);
    }

    // Track current run across all input files so adjacent identical chars merge
    int has_char = 0;
    char current = 0;
    int32_t count = 0;

    for (int i = 1; i < argc; i++) {
        FILE *fp = fopen(argv[i], "rb");
        if (fp == NULL) {
            printf("my-zip: cannot open file\n");
            exit(1);
        }

        int c;
        while ((c = fgetc(fp)) != EOF) {
            char ch = (char)c;
            if (!has_char) {
                current = ch;
                count = 1;
                has_char = 1;
            } else if (ch == current) {
                count++;
            } else {
                write_run(count, current);
                current = ch;
                count = 1;
            }
        }

        fclose(fp);
    }

    // Flush the final run if any input was read
    if (has_char) {
        write_run(count, current);
    }

    return 0;
}
