# Session 10: Inter-Process Communication - Full Contents

## 0. Pitch

- **demo**: `lsof -p $(pidof Discord | head -1) -a -d 0-1023`: show how many are sockets, FIFOs and pipes
- **demo**: `subprocess.Popen()` in Python

## 1. Reminders: File Descriptors, File Descriptor Table, I/O Channels

- interaction with the outside world is via an I/O channel
- I/O channel presented as a file descriptor
- file descriptor table is a per-process array of file descriptors: `struct io_channel *fdt[MAX_FILES]`
- **diagram**: process, file descriptors, file descriptor table, I/O channels

## 2. Stream vs Block I/O Channels

- use of buffers
- **diagram**: stream vs block
- stream: "pipe" buffer, producer-consumer, ring buffers
- block: "area" buffers, seek operations, sync with underlying storage
- inter-process channels are stream
- char devices are process-to-device channels: stream - terminal, keyboard, serial communication
- block devices are process-to-device channels: block - disks, storage
- block devices related to storage, the I/O channels reference files: regular files, directories
- inter-process channels reference pipes and sockets

## 3. Inter-Process Channels

- you could communicate between processes via files: one writes, notifies the other, the other reads; you need a notification / synchronization mechanism
- similarly you could communicate with share memory: create memory area, one writes, notifies the other, the other reads; again, you need a notification / synchronization mechanism
- the actual inter-process channel is a stream channel with two endpoints, one for each process (a file descriptor): processes send / receive through the endpoint
- prime operations are `send()` and `recv()`, synchronization is handled internally by the kernel
- typically the implementation has a ring buffer
- **diagram**: send and receive using the user mode / kernel mode separation and the ring buffer implemented in the kernel
- the "open" operation creates the I/O channel (with the buffer) or attaches to the existing channel
- the "open" operation needs a name / identifier to identify the channel - this depends on the channel type

## 4. Pipes and Buffers

- two types of inter-process channels: single buffer (pipes - one buffer for both endpoints) vs 4 buffers (sockets - 2 buffers for each endpoint): unidirectional vs bi-directional
- **diagram**: single buffer channels vs multi-buffer channels: send / receive in each
- identifying the channel to "attach" to:
  - pipes: inherited (related processes)
  - FIFO: filesystem entry
  - UNIX socket: filesystem entry (created by server)
  - network socket: source IP address, destination IP address, source port, destination port
- we present sockets in the next session
- **demo**: bidirectional communication with pipes, FIFOs

## 5. Redirection

- two FDT entries pointing to the same I/O channel
- **diagram**: redirection
- **demo**: redirect standard output
- **demo**: implement the `|` shell operator

## Conclusion and Takeaways

- I/O channels are stream channels and block channels.
- Stream channels are implemented as ring buffers: one side pushes data, the other side pulls data.
- Char devices, pipes, FIFOs, sockets are stream channels.
- Inter-process stream channels have two endpoints, one in each process, with a ring buffer part part the implementation.
- Main operations are `send()` and `recv()`. `open()` operations require an identifier: this depends on the channel type.
- Pipes and FIFOs have one buffer, sockets have 4 buffers (2 per socket, receive and send buffer).
- Redirection can be used to point file descriptors to other channel; this is how the pipe operator is implemented.
