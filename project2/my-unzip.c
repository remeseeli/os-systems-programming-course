#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

// Decompresses a single RLE-encoded file to stdout
static void unzip_file(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) {
        printf("my-unzip: cannot open file\n");
        exit(1);
    }

    int32_t count;
    char ch;

    // Read 5-byte entries (4-byte count + 1-byte character) until EOF
    while (fread(&count, sizeof(int32_t), 1, fp) == 1 &&
           fread(&ch, sizeof(char), 1, fp) == 1) {
        for (int32_t i = 0; i < count; i++) {
            putchar((unsigned char)ch);
        }
    }

    fclose(fp);
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("my-unzip: file1 [file2 ...]\n");
        exit(1);
    }

    // Decompress each file in order into a single output stream
    for (int i = 1; i < argc; i++) {
        unzip_file(argv[i]);
    }

    return 0;
}
