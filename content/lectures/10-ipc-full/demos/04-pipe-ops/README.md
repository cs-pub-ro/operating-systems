# Demo: Pipes and Buffers

| Demo | What it shows |
| --- | --- |
| [`pipe/`](pipe) | A request and a reply between a parent and its child, through two pipes. |
| [`fifo/`](fifo) | The same between two programs started separately, through two FIFOs. |
| [`pipe-capacity/`](pipe-capacity) | A pipe holds 64 KiB, and a write to a full pipe waits for the reader. |
| [`pipe-ends/`](pipe-ends) | What `read()` and `write()` do when the other end of a pipe is closed, and when it only seems to be. |
