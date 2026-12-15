# Project 3: wish (Unix Shell)

A simple Unix shell supporting interactive and batch modes, built-in commands (`exit`, `cd`, `path`), output/error redirection (`>`), parallel execution (`&`), and descriptive error messages to `stderr`.

You can compile it with `gcc`:

```bash
gcc -Wall -Wextra -Werror -o wish wish.c
```

The shell can be invoked in two ways:

```bash
# Interactive mode
./wish

# Batch mode
./wish batch.txt
```

Supported features inside the shell:

```bash
# Built-in commands
wish> path /bin /usr/bin
wish> cd /tmp
wish> exit

# Redirection (redirects both stdout and stderr)
wish> ls -la > output.txt

# Parallel execution
wish> echo first & echo second & ls
```
