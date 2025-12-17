# Choice

A command-line utility to manually sort each line into two files (piles).

Input text with either a file or stdin and specify two piles to output to. Then use your left or right arrow key to choose which pile to put each line in.

### To compile:

```bash
gcc -s -O2 choice.c -o choice
```

To install, either put the executable in `~/.local/bin/`, `/usr/bin/`, or `/usr/local/bin/`.

### Examples:

Use `-h` or `--help` for help.

**Basic usage:**
```bash
choice -i inputfile pile1 pile2
```

**Input from pipe:**
```bash
echo "hello" | choice pile1 pile2
```

**Use with a package manager (APT):**
```bash
apt list --installed | tail -n +2 | cut -d/ -f1 | choice -qc -x "apt show" keep remove
```
*This will allow you to choose which packages to keep and which to remove. You will have to remove the packages in* `remove` *manually.*

*WARNING: The* `-x` *or* `--command` *flag will execute commands without sanitization. Do not use this on files/inputs you do not trust.*

**Use with a package manager (Pacman):**
```bash
pacman -Qq | choice -qc -x "pacman -Qi" keep remove
```

**Use with TMUX:**  
*See* `tmux-example/example.sh`