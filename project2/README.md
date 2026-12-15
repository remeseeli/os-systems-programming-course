# Project 2: Unix Utilities

Simple C implementations of four Unix utilities: `my-cat`, `my-grep`, `my-zip`, and `my-unzip`.

You can compile them with `gcc`:

```bash
gcc -Wall -Werror -o my-cat my-cat.c
gcc -Wall -Werror -o my-grep my-grep.c
gcc -Wall -Werror -o my-zip my-zip.c
gcc -Wall -Werror -o my-unzip my-unzip.c
```

Usage examples:

```bash
# Print one or more files
./my-cat file1.txt file2.txt

# Search for a term in files or stdin
./my-grep foo bar.txt
echo "found foo!" | ./my-grep foo

# Compress and decompress with run-length encoding
./my-zip file1.txt file2.txt > compressed.z
./my-unzip compressed.z
```
