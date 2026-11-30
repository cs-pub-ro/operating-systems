# Demo: Redirection

| Demo | What it shows |
| --- | --- |
| [`redirect-stdout/`](redirect-stdout) | The standard output sent to a file with `dup2()`: in the process itself, and in a child before it runs `ls`. |
| [`implement-pipe/`](implement-pipe) | `./writer \| ./reader` done by hand with `pipe()`, `fork()`, `dup2()` and `exec()`, and compared with what the shell does. |
