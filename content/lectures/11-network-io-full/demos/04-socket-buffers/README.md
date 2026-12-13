# Demo: Socket Buffers

| Demo | What it shows |
| --- | --- |
| [`send-until-full/`](send-until-full) | A client that sends to a server that does not receive: the buffers fill, and the client sleeps inside `send()`. |
| [`boundaries/`](boundaries) | Three messages sent with three calls: one run of bytes on a stream socket, three messages on a datagram socket. |
