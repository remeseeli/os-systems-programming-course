# Project 1: reverse.c

The program reads lines from standard input or a file and outputs them in reverse order to standard output or a specified output file.

You can compile it with `gcc`:

```bash
gcc -Wall -Wextra -o reverse reverse.c
```

The program can be invoked in three ways:

```bash
# Read from stdin, write to stdout (end input with Ctrl+D)
./reverse

# Read from input file, write to stdout
./reverse input.txt

# Read from input file, write to output file
./reverse input.txt output.txt
```
