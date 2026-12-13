#!/usr/bin/env python3
"""Build the lecture 11 figures: the storyline and the ten content figures.

    ./build_media11.py            # into content/lectures/11-network-io-*/media
    ./build_media11.py out-dir    # somewhere else, to look before overwriting

Each figure is written as an .excalidraw file with its SVG beside it.  With no
argument, both files are also copied into the -live half, so that each half
carries its figures and their sources.
"""
import os
import shutil
import sys

from exlib import *

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FULL = os.path.join(ROOT, 'content', 'lectures', '11-network-io-full', 'media')
LIVE = os.path.join(ROOT, 'content', 'lectures', '11-network-io-live', 'media')
OUT = sys.argv[1] if len(sys.argv) > 1 else FULL

WHITE = '#ffffff'


def tcircle(f, cx, cy, label, color, r=13, size=10):
    f.circle(cx, cy, r, color, sw=1)
    f.ctext(cx, cy, label, size, color)


def panel(f, x, y, w, h, title, color, sub=None):
    f.rect(x, y, w, h, color[0], sw=1, style='dashed')
    f.text(x + 20, y + 14, title, 18, color)
    if sub:
        f.text(x + 20, y + 42, sub, 13, GRAY)


def cells(f, x, y, n, w, h, color, filled=None, labels=None, size=14):
    """A buffer as a row of n slots; `filled` says which hold data."""
    for i in range(n):
        full = filled is None or i in filled
        if full:
            f.rect(x + i * w, y, w, h, color, sw=1, round=False)
        else:
            f.rect(x + i * w, y, w, h, GRAY[0], bg=WHITE, sw=1, style='dashed', round=False)
        if labels and full and labels[i].strip():
            f.ctext(x + i * w + w / 2, y + h / 2, labels[i], size, color)


def note(f, x, y, w, lines, size=15):
    f.rect(x, y, w, 14 + len(lines) * 24, YELLOW, sw=1)
    for i, line in enumerate(lines):
        f.text(x + 20, y + 10 + i * 24, line, size)


def table(f, x, y, rows, w=130, h=34):
    """A descriptor table: rows are (number, what it leads to, colour)."""
    for i, (n, what, c) in enumerate(rows):
        f.rect(x, y + i * h, w, h, c, sw=1, round=False)
        f.text(x + 10, y + i * h + 8, n, 14, c)
        f.text(x + w - 10, y + i * h + 10, what, 12, c, 'right')


def socket_box(f, x, y, color, title='socket', send=(1, 2), recv=(2,), w=120, h=150):
    """A socket: a box with a send buffer and a receive buffer in it."""
    f.rect(x, y, w, h, color[0], sw=2)
    f.text(x + w / 2, y + 6, title, 13, color, 'center')
    f.text(x + w / 2, y + 32, 'send buffer', 11, GRAY, 'center')
    cells(f, x + 12, y + 50, 4, (w - 24) / 4, 24, color, filled=list(send))
    f.text(x + w / 2, y + 88, 'receive buffer', 11, GRAY, 'center')
    cells(f, x + 12, y + 106, 4, (w - 24) / 4, 24, color, filled=list(recv))


# ----------------------------------------------------------------------------
# The storyline
# ----------------------------------------------------------------------------

def p_hook(f, cx, cy, c):
    f.box(cx - 44, cy - 50, 88, 28, 'server :4242', c, 11, sw=1)
    for k, col in enumerate([BLUE, GREEN, GRAPE]):
        x = cx - 40 + k * 40
        tcircle(f, x, cy + 12, 'c%d' % (k + 1), col, 12)
        f.arrow([(x, cy - 2), (cx - 20 + k * 20, cy - 20)], col, sw=1)
    f.ctext(cx, cy + 40, 'one port,', 10, GRAY)
    f.ctext(cx, cy + 54, 'three talks', 10, GRAY)


def p_recap(f, cx, cy, c):
    tcircle(f, cx - 50, cy - 20, 'P1', BLUE, 13)
    tcircle(f, cx + 50, cy - 20, 'P2', GREEN, 13)
    cells(f, cx - 30, cy - 30, 4, 15, 20, c, filled=[1, 2])
    f.arrow([(cx - 36, cy - 20), (cx - 32, cy - 20)], c, sw=1)
    f.arrow([(cx + 32, cy - 20), (cx + 36, cy - 20)], c, sw=1)
    f.ctext(cx, cy + 14, 'a pipe: one way,', 11, c)
    f.ctext(cx, cy + 30, 'one family', 11, c)
    f.ctext(cx, cy + 54, 'from lecture 10', 10, GRAY)


def p_four(f, cx, cy, c):
    for x in [cx - 52, cx + 12]:
        f.rect(x, cy - 48, 40, 56, c[0], sw=1)
        cells(f, x + 6, cy - 40, 2, 14, 16, c)
        cells(f, x + 6, cy - 16, 2, 14, 16, c, filled=[0])
    f.arrow([(cx - 10, cy - 32), (cx + 10, cy - 8)], c, sw=1)
    f.arrow([(cx + 10, cy - 32), (cx - 10, cy - 8)], c, sw=1)
    f.ctext(cx, cy + 28, 'two sockets,', 11, c)
    f.ctext(cx, cy + 44, 'both ways', 11, c)


def p_name(f, cx, cy, c):
    f.box(cx - 54, cy - 44, 108, 26, '/run/app.sock', TEAL, 11, sw=1)
    f.box(cx - 54, cy - 8, 108, 26, '10.0.0.7 : 443', VIOLET, 11, sw=1)
    f.ctext(cx, cy + 36, 'a path,', 10, GRAY)
    f.ctext(cx, cy + 50, 'or an address', 10, GRAY)


def p_network(f, cx, cy, c):
    for x, name in [(cx - 56, 'A'), (cx + 24, 'B')]:
        f.rect(x, cy - 44, 32, 40, c, sw=1)
        f.ctext(x + 16, cy - 24, name, 14, c)
    f.line([(cx - 22, cy - 24), (cx - 10, cy - 34), (cx + 2, cy - 14), (cx + 12, cy - 30), (cx + 22, cy - 24)],
           c, sw=2, curve=True)
    f.ctext(cx, cy + 16, 'the same calls,', 11, c)
    f.ctext(cx, cy + 32, 'a longer road', 11, c)
    f.ctext(cx, cy + 54, '3 us, or 5 ms', 10, GRAY)


def p_server(f, cx, cy, c):
    tcircle(f, cx, cy - 28, 'S', c, 20, 16)
    for k, (dx, col) in enumerate([(-44, BLUE), (0, ORANGE), (44, GRAPE)]):
        tcircle(f, cx + dx, cy + 22, 'c', col, 11)
        f.arrow([(cx + dx * 0.9, cy + 9), (cx + dx * 0.4, cy - 8)], col, sw=1)
    f.ctext(cx, cy + 46, 'one waits,', 10, GRAY)
    f.ctext(cx, cy + 60, 'many come', 10, GRAY)


def p_calls(f, cx, cy, c):
    for i, s in enumerate(['socket', 'bind', 'listen', 'accept']):
        f.text(cx - 34, cy - 46 + i * 17, s, 12, ORANGE)
    for i, s in enumerate(['socket', 'connect']):
        f.text(cx + 62, cy - 12 + i * 17, s, 12, c, 'right')
    f.ctext(cx, cy + 36, 'four calls here,', 10, GRAY)
    f.ctext(cx, cy + 50, 'two calls there', 10, GRAY)


def p_rooms(f, cx, cy, c):
    rows = [('3', 'listen', c), ('4', 'c1', BLUE), ('5', 'c2', GREEN), ('6', 'c3', GRAPE)]
    for i, (n, what, col) in enumerate(rows):
        y = cy - 46 + i * 18
        f.rect(cx - 34, y, 88, 18, col, sw=1, round=False)
        f.text(cx - 28, y + 2, n, 11, col)
        f.text(cx + 48, y + 2, what, 11, col, 'right')
    f.ctext(cx, cy + 40, '3 clients,', 11, c)
    f.ctext(cx, cy + 56, '4 sockets', 11, c)


def envelope(f, x, y, color, w=26, h=18):
    f.rect(x, y, w, h, color, sw=1, round=False)
    f.line([(x, y), (x + w / 2, y + h / 2), (x + w, y)], color, sw=1)


def p_datagram(f, cx, cy, c):
    for k in range(3):
        envelope(f, cx - 50, cy - 38 + k * 24, c)
        f.arrow([(cx - 20, cy - 29 + k * 24), (cx + 14, cy - 12 + k * 4)], c, sw=1)
    f.box(cx + 16, cy - 26, 44, 36, 'one\nsocket', c, 10, sw=1)
    f.ctext(cx + 10, cy + 40, 'messages,', 10, GRAY)
    f.ctext(cx, cy + 54, 'no connection', 10, GRAY)


def p_block(f, cx, cy, c):
    cells(f, cx - 36, cy - 50, 6, 12, 18, c)
    f.text(cx - 36, cy - 28, 'full: send() sleeps', 9, c)
    cells(f, cx - 36, cy + 2, 6, 12, 18, GRAY, filled=[])
    f.text(cx - 46, cy + 24, 'empty: recv() sleeps', 9, GRAY)
    f.ctext(cx, cy + 54, 'recv() = 0: closed', 10, c)


def p_pool(f, cx, cy, c):
    for k in range(3):
        tcircle(f, cx - 52, cy - 30 + k * 24, 'c', GRAY, 10, 9)
    f.arrow([(cx - 38, cy - 6), (cx - 22, cy - 6)], INK, sw=1)
    cells(f, cx - 20, cy - 16, 2, 14, 20, YELLOW)
    f.arrow([(cx + 10, cy - 6), (cx + 26, cy - 6)], INK, sw=1)
    for k in range(4):
        f.rect(cx + 28, cy - 44 + k * 20, 28, 16, c, sw=1)
    f.ctext(cx, cy + 40, 'a queue, and', 10, GRAY)
    f.ctext(cx, cy + 54, 'a pool of workers', 10, GRAY)


def p_flag(f, cx, cy, c):
    f.line([(cx - 20, cy - 50), (cx - 20, cy + 50)], GRAY, sw=3)
    f.poly([(cx - 20, cy - 48), (cx + 40, cy - 30), (cx - 20, cy - 10)], c)
    f.ctext(cx + 16, cy + 14, 'a descriptor,', 11, c)
    f.ctext(cx + 16, cy + 30, 'an address,', 11, c)
    f.ctext(cx + 16, cy + 46, 'two buffers', 11, c)


STATIONS = [
    ('THE HOOK', 'one port, three conversations at once', ORANGE, p_hook),
    ('WHERE WE LEFT OFF', 'a pipe goes one way, inside a family', BLUE, p_recap),
    ('FOUR BUFFERS', 'a pair of sockets talks both ways', GRAPE, p_four),
    ('A NAME FOR A SOCKET', 'a path, or an IP address and a port', TEAL, p_name),
    ('ACROSS THE NETWORK', 'the same socket, a longer road', VIOLET, p_network),
    ('SERVER AND CLIENT', 'one waits at an address, the others come', GREEN, p_server),
    ('THE CALLS', 'how a connection is made', BLUE, p_calls),
    ('ONE SOCKET PER CLIENT', 'accept() returns a new socket every time', ORANGE, p_rooms),
    ('OR NO CONNECTION', 'datagrams: one socket for everybody', TEAL, p_datagram),
    ('FULL AND EMPTY', 'send() and recv() wait for each other', RED, p_block),
    ('MANY CLIENTS AT ONCE', 'one waiting call must not stop the rest', GREEN, p_pool),
    ('THE TAKEAWAY', 'a descriptor, an address, two buffers', ORANGE, p_flag),
]


def storyline():
    f = Fig('storyline-11')
    cxs = [170, 510, 850, 1190]
    cys = [200, 570, 940]
    R = 80
    f.text(680, 10, 'Network I/O: the story', 34, INK, 'center')
    pos = []
    for i in range(12):
        row, k = divmod(i, 4)
        col = k if row != 1 else 3 - k
        pos.append((cxs[col], cys[row]))
    for i, (cx, cy) in enumerate(pos):
        title, sub, c, pic = STATIONS[i]
        f.circle(cx, cy, R, c[0], bg=WHITE, sw=3)
        pic(f, cx, cy, c)
        f.circle(cx - 60, cy - 66, 22, c, sw=3)
        f.ctext(cx - 60, cy - 66, str(i + 1), 22, c)
        f.text(cx, cy + 98, title, 21, c, 'center')
        f.text(cx, cy + 130, sub, 15, GRAY, 'center')
    for i in range(11):
        (x0, y0), (x1, y1) = pos[i], pos[i + 1]
        if y0 == y1:
            d = 1 if x1 > x0 else -1
            f.arrow([(x0 + d * 92, y0), (x1 - d * 92, y1)], INK, sw=3)
        else:
            side = 1 if x0 > 600 else -1
            f.arrow([(x0 + side * 88, y0 + 30), (x0 + side * 165, (y0 + y1) / 2 - 10),
                     (x1 + side * 96, y1 - 20)], INK, sw=3, curve=True)
    f.save(OUT + '/00-pitch/storyline')


# ----------------------------------------------------------------------------
# 00. Pitch
# ----------------------------------------------------------------------------

def one_port():
    f = Fig('one-port')
    f.text(40, 20, 'One port, three clients, four sockets', 26)
    # the clients
    f.text(125, 100, 'three client processes', 13, GRAY, 'center')
    clients = [('CLIENT 1', BLUE, '45382', 130), ('CLIENT 2', GREEN, '45390', 250), ('CLIENT 3', GRAPE, '45396', 370)]
    for name, col, port, y in clients:
        f.rect(40, y, 170, 90, col, sw=2)
        f.text(125, y + 8, name, 15, col, 'center')
        f.text(56, y + 36, 'descriptor 3', 13, col)
        f.text(56, y + 58, '127.0.0.1:' + port, 12, GRAY)
    # the server and its table
    f.rect(880, 130, 190, 330, ORANGE, sw=2)
    f.text(975, 140, 'SERVER', 16, ORANGE, 'center')
    f.text(896, 180, 'one process,', 13)
    f.text(896, 202, 'one port: 4242', 13)
    f.text(896, 250, 'accept() returned', 12, GRAY)
    f.text(896, 268, 'a new descriptor', 12, GRAY)
    f.text(896, 286, 'for each client', 12, GRAY)
    f.text(735, 108, 'file descriptor table', 13, GRAY, 'center')
    table(f, 620, 130, [('0', 'terminal', GRAY), ('1', 'terminal', GRAY), ('2', 'terminal', GRAY),
                        ('3', 'listening, port 4242', ORANGE), ('4', 'connection 1', BLUE),
                        ('5', 'connection 2', GREEN), ('6', 'connection 3', GRAPE)], w=230, h=40)
    # connections
    for (name, col, port, y), row in zip(clients, [4, 5, 6]):
        ty = 130 + row * 40 + 20
        f.arrow([(214, y + 45), (616, ty)], col, sw=2, start='arrow')
    f.text(415, 150, 'three connections,', 13, GRAY, 'center')
    f.text(415, 170, 'all to port 4242', 13, GRAY, 'center')
    f.text(600, 244, 'waits for', 12, ORANGE, 'right')
    f.text(600, 262, 'new clients', 12, ORANGE, 'right')
    note(f, 40, 500, 1030, [
        'The server has one address, and every client connects to it. What keeps the three conversations apart is in the',
        'table of the server: one socket that only waits for clients, and one more socket for each client that came.'])
    f.save(OUT + '/00-pitch/one-port')


# ----------------------------------------------------------------------------
# 01. Reminder: pipes and sockets
# ----------------------------------------------------------------------------

def pipes_vs_sockets():
    f = Fig('pipes-vs-sockets')
    f.text(40, 20, 'A pipe, and a pair of sockets', 26)
    panel(f, 40, 80, 480, 420, 'A PIPE: ONE BUFFER, ONE WAY', ORANGE)
    tcircle(f, 96, 170, 'P1', BLUE, 24, 14)
    cells(f, 180, 152, 8, 25, 36, ORANGE, filled=[3, 4, 5])
    tcircle(f, 464, 170, 'P2', GREEN, 24, 14)
    f.arrow([(124, 170), (176, 170)], ORANGE, sw=3)
    f.arrow([(384, 170), (436, 170)], ORANGE, sw=3)
    f.text(150, 136, 'write end', 12, ORANGE, 'center')
    f.text(410, 136, 'read end', 12, ORANGE, 'center')
    f.text(60, 222, 'One descriptor writes, the other reads.', 13)
    f.text(60, 246, 'A request and a reply need two pipes.', 13)
    f.text(60, 296, 'The other process gets its end by inheritance:', 13, ORANGE)
    f.text(60, 320, 'pipe(), then fork().', 13, ORANGE)
    f.text(60, 370, 'A FIFO is a pipe with a path, still one way.', 13)
    f.text(60, 440, 'pipes and FIFOs', 13, ORANGE)
    f.text(60, 464, 'lecture 10', 12, GRAY)

    panel(f, 550, 80, 520, 420, 'A PAIR OF SOCKETS: FOUR BUFFERS, BOTH WAYS', GRAPE)
    tcircle(f, 600, 215, 'P1', BLUE, 24, 14)
    tcircle(f, 1020, 215, 'P2', GREEN, 24, 14)
    socket_box(f, 650, 136, GRAPE)
    socket_box(f, 850, 136, GRAPE)
    f.arrow([(772, 198), (848, 254)], GRAPE, sw=2)
    f.arrow([(848, 198), (772, 254)], GRAPE, sw=2)
    f.arrow([(626, 215), (648, 215)], GRAPE, sw=2, start='arrow')
    f.arrow([(972, 215), (994, 215)], GRAPE, sw=2, start='arrow')
    f.text(570, 306, 'Each process has one descriptor, and sends and', 13)
    f.text(570, 330, 'receives on it. What one sends, the other receives.', 13)
    f.text(570, 370, 'The other process finds the channel by a name:', 13, GRAPE)
    f.text(570, 394, 'a path, or an IP address and a port.', 13, GRAPE)
    f.text(570, 440, 'Unix sockets and network sockets', 13, GRAPE)
    f.text(570, 464, 'this lecture', 12, GRAY)
    f.save(OUT + '/01-reminder/pipes-vs-sockets')


def socket_structure():
    f = Fig('socket-structure')
    f.text(40, 20, 'From a descriptor to a socket', 26)
    f.line([(228, 76), (228, 440)], GRAY, sw=1, style='dashed')
    f.text(216, 80, 'user mode', 13, GRAY, 'right')
    f.text(240, 80, 'kernel mode', 13, GRAY)
    # the process
    f.rect(40, 130, 170, 200, BLUE, sw=2)
    f.text(125, 140, 'PROCESS', 16, BLUE, 'center')
    f.text(56, 184, 'fd = socket(...);', 13)
    f.text(56, 208, 'send(fd, buf, n, 0);', 13)
    f.text(56, 262, 'all it holds', 12, GRAY)
    f.text(56, 280, 'is the number 3', 12, GRAY)
    # the table
    f.text(315, 108, 'file descriptor table', 13, GRAY, 'center')
    table(f, 250, 130, [('0', 'terminal', GRAY), ('1', 'terminal', GRAY), ('2', 'terminal', GRAY),
                        ('3', 'socket', GRAPE), ('4', '', GRAY)], w=130, h=40)
    f.arrow([(384, 270), (456, 270)], GRAPE, sw=2)
    # the socket structure
    f.rect(460, 120, 300, 300, GRAPE[0], sw=2)
    f.text(610, 130, 'SOCKET', 16, GRAPE, 'center')
    rows = [('family', 'Unix, or Internet'), ('type', 'stream, or datagram'), ('state', 'connected'),
            ('local address', '10.0.0.5 : 45382'), ('remote address', '10.0.0.7 : 4242'),
            ('send buffer', ''), ('receive buffer', '')]
    for i, (k, v) in enumerate(rows):
        y = 166 + i * 34
        f.rect(476, y, 268, 34, GRAPE[0], sw=1, round=False)
        f.text(486, y + 9, k, 13, GRAPE)
        f.text(734, y + 9, v, 13, INK, 'right')
    # the buffers
    f.text(940, 300, 'send buffer', 13, GRAPE, 'center')
    cells(f, 840, 322, 8, 25, 30, GRAPE, filled=[2, 3, 4, 5])
    f.text(940, 372, 'receive buffer', 13, GRAPE, 'center')
    cells(f, 840, 394, 8, 25, 30, GRAPE, filled=[4, 5])
    f.arrow([(746, 353), (836, 338)], GRAPE, sw=1)
    f.arrow([(746, 387), (836, 408)], GRAPE, sw=1)
    f.text(790, 196, 'the two addresses', 13, GRAY)
    f.text(790, 218, 'identify the channel', 13, GRAY)
    f.arrow([(800, 244), (750, 284)], GRAY, sw=1)
    note(f, 40, 460, 1040, [
        'socket() creates the structure and returns the lowest free entry of the table, as open() and pipe() do.',
        'The structure says what kind of socket it is and who is at the other end, and it has two buffers of its own.'])
    f.save(OUT + '/01-reminder/socket-structure')


# ----------------------------------------------------------------------------
# 02. Types of sockets
# ----------------------------------------------------------------------------

def stack(f, x, y, color, w=120):
    """The layers a network socket sends through, top to bottom."""
    for i, s in enumerate(['socket', 'TCP or UDP', 'IP', 'network card']):
        f.box(x, y + i * 44, w, 36, s, color, 13, sw=1)
        if i < 3:
            f.arrow([(x + w / 2, y + i * 44 + 36), (x + w / 2, y + i * 44 + 44)], color, sw=1, start='arrow')


def local_vs_network():
    f = Fig('local-vs-network')
    f.text(40, 20, 'Local sockets and network sockets', 26)
    panel(f, 40, 80, 460, 480, 'A UNIX SOCKET: ONE MACHINE', TEAL)
    f.rect(60, 130, 420, 250, GRAY[0], sw=1)
    f.text(74, 138, 'one machine, one kernel', 12, GRAY)
    tcircle(f, 120, 200, 'P1', BLUE, 24, 14)
    tcircle(f, 420, 200, 'P2', GREEN, 24, 14)
    f.box(90, 270, 110, 40, 'socket', TEAL, 13, sw=2)
    f.box(340, 270, 110, 40, 'socket', TEAL, 13, sw=2)
    f.arrow([(132, 226), (142, 268)], TEAL, sw=2, start='arrow')
    f.arrow([(408, 226), (398, 268)], TEAL, sw=2, start='arrow')
    f.arrow([(204, 290), (336, 290)], TEAL, sw=3, start='arrow')
    f.text(270, 262, 'a copy, in memory', 12, TEAL, 'center')
    f.text(270, 328, 'name: a path, /run/app.sock', 13, TEAL, 'center')
    f.text(60, 400, 'The kernel copies the bytes from one socket', 13)
    f.text(60, 424, 'to the other. Nothing leaves the machine.', 13)
    f.text(60, 464, 'A round trip: about 3 microseconds.', 13, TEAL)
    f.text(60, 504, 'a display server, a database on the same host,', 12, GRAY)
    f.text(60, 524, 'the Docker daemon', 12, GRAY)

    panel(f, 530, 80, 640, 480, 'A NETWORK SOCKET: ANY TWO MACHINES', VIOLET)
    f.rect(550, 130, 200, 250, GRAY[0], sw=1)
    f.text(564, 138, 'host A', 12, GRAY)
    f.rect(950, 130, 200, 250, GRAY[0], sw=1)
    f.text(964, 138, 'host B', 12, GRAY)
    tcircle(f, 590, 180, 'P1', BLUE, 20, 13)
    tcircle(f, 1110, 180, 'P2', GREEN, 20, 13)
    stack(f, 620, 196, VIOLET)
    stack(f, 960, 196, VIOLET)
    f.arrow([(606, 196), (618, 208)], VIOLET, sw=1, start='arrow')
    f.arrow([(1094, 196), (1082, 208)], VIOLET, sw=1, start='arrow')
    f.line([(744, 346), (790, 330), (830, 362), (870, 330), (910, 362), (956, 346)], VIOLET, sw=3, curve=True)
    f.text(850, 296, 'the network', 13, VIOLET, 'center')
    f.text(850, 180, 'name: an IP address', 13, VIOLET, 'center')
    f.text(850, 202, 'and a port,', 13, VIOLET, 'center')
    f.text(850, 224, '10.0.0.7 : 443', 13, VIOLET, 'center')
    f.text(550, 400, 'The bytes are cut into packets, addressed, sent through a network card', 13)
    f.text(550, 424, 'and put back together at the other end.', 13)
    f.text(550, 464, 'A round trip: 5 microseconds to this same machine (127.0.0.1),', 13, VIOLET)
    f.text(550, 488, '5 milliseconds to a server in another city.', 13, VIOLET)
    f.text(550, 524, 'a web server, SSH, anything on another machine', 12, GRAY)
    f.save(OUT + '/02-socket-types/local-vs-network')


# ----------------------------------------------------------------------------
# 03. Socket operations
# ----------------------------------------------------------------------------

def client_server():
    f = Fig('client-server')
    f.text(40, 20, 'The client-server model', 26)
    # the server
    f.rect(700, 150, 240, 240, ORANGE, sw=2)
    f.text(820, 162, 'SERVER', 18, ORANGE, 'center')
    f.text(720, 210, 'starts first', 14)
    f.text(720, 238, 'has a known address', 14)
    f.text(720, 266, 'waits', 14)
    f.text(720, 294, 'answers requests', 14)
    f.text(720, 340, 'one', 14, ORANGE)
    # the clients
    cl = [(BLUE, 120), (GREEN, 230), (GRAPE, 340)]
    for i, (col, y) in enumerate(cl):
        f.rect(60, y, 190, 80, col, sw=2)
        f.text(155, y + 10, 'CLIENT', 15, col, 'center')
        f.text(155, y + 40, 'request, then wait', 12, GRAY, 'center')
        ty = 220 + i * 50
        f.arrow([(254, y + 30), (696, ty)], col, sw=2)
        f.arrow([(696, ty + 16), (254, y + 52)], col, sw=1, style='dashed')
    f.text(470, 150, 'requests', 13, INK, 'center')
    f.text(470, 380, 'replies', 13, GRAY, 'center')
    f.text(60, 440, 'start when they need something', 14)
    f.text(60, 468, 'know the address of the server', 14)
    f.text(60, 496, 'come and go', 14)
    f.text(60, 532, 'many', 14, BLUE)
    note(f, 330, 440, 760, [
        'The two roles are not symmetric. The server is the one that can be found:',
        'it binds a socket to an address and waits. A client needs no address',
        'that anybody knows; it only needs the address of the server.'])
    f.save(OUT + '/03-socket-ops/client-server')


def sequence():
    f = Fig('sequence')
    f.text(40, 20, 'The calls of a connection', 26)
    sx, cx = 300, 860
    f.rect(sx - 130, 80, 260, 44, ORANGE, sw=2)
    f.text(sx, 90, 'SERVER', 18, ORANGE, 'center')
    f.rect(cx - 130, 80, 260, 44, BLUE, sw=2)
    f.text(cx, 90, 'CLIENT', 18, BLUE, 'center')
    f.line([(sx, 124), (sx, 640)], ORANGE, sw=1, style='dashed')
    f.line([(cx, 124), (cx, 640)], BLUE, sw=1, style='dashed')

    def step(x, y, s, col, w=220):
        f.box(x - w / 2, y, w, 36, s, col, 14, sw=1, bg=WHITE)

    step(sx, 144, 'socket()', ORANGE)
    step(sx, 194, 'bind(address)', ORANGE)
    step(sx, 244, 'listen()', ORANGE)
    step(sx, 294, 'accept()  ...waits', ORANGE)
    step(cx, 244, 'socket()', BLUE)
    step(cx, 294, 'connect(address)', BLUE)
    f.arrow([(cx - 114, 312), (sx + 114, 312)], INK, sw=2)
    f.text(580, 286, 'a connection is made', 13, INK, 'center')
    step(sx, 354, 'accept() = a new socket', ORANGE, 240)
    step(cx, 404, 'send(request)', BLUE)
    step(sx, 404, 'recv()', ORANGE)
    f.arrow([(cx - 114, 422), (sx + 114, 422)], BLUE, sw=2)
    step(sx, 464, 'send(reply)', ORANGE)
    step(cx, 464, 'recv()', BLUE)
    f.arrow([(sx + 114, 482), (cx - 114, 482)], ORANGE, sw=2)
    step(cx, 534, 'close()', BLUE)
    step(sx, 534, 'recv() = 0', ORANGE)
    f.arrow([(cx - 114, 552), (sx + 114, 552)], GRAY, sw=2, style='dashed')
    step(sx, 594, 'close()', ORANGE)
    f.text(40, 152, 'create', 13, GRAY)
    f.text(40, 202, 'take an address', 13, GRAY)
    f.text(40, 252, 'start waiting', 13, GRAY)
    f.text(40, 412, 'talk', 13, GRAY)
    f.text(40, 542, 'end', 13, GRAY)
    f.text(1010, 252, 'create', 13, GRAY)
    f.text(1010, 302, 'find the server', 13, GRAY)
    note(f, 40, 660, 1100, [
        'The server makes four calls before a client can reach it, and the client makes two. After that the two are equal:',
        'each has one socket, and sends and receives on it. The server goes back to accept() for the next client.'])
    f.save(OUT + '/03-socket-ops/sequence')


def stream_vs_datagram():
    f = Fig('stream-vs-datagram')
    f.text(40, 20, 'A connection for each client, or one socket for all', 26)
    cols = [BLUE, GREEN, GRAPE]
    panel(f, 40, 80, 540, 470, 'STREAM SOCKETS (TCP)', ORANGE)
    f.rect(360, 130, 200, 250, ORANGE, sw=2)
    f.text(460, 138, 'SERVER', 15, ORANGE, 'center')
    f.box(380, 170, 160, 34, 'listening socket', ORANGE, 13, sw=2, bg=WHITE)
    for i, col in enumerate(cols):
        f.box(380, 224 + i * 48, 160, 34, 'connection socket', col, 13, sw=1)
        tcircle(f, 96, 241 + i * 48, 'C%d' % (i + 1), col, 20, 13)
        f.box(140, 224 + i * 48, 80, 34, 'socket', col, 13, sw=1)
        f.arrow([(224, 241 + i * 48), (376, 241 + i * 48)], col, sw=2, start='arrow')
    f.text(300, 164, 'new clients', 12, ORANGE, 'center')
    f.arrow([(264, 196), (376, 188)], ORANGE, sw=1, style='dashed')
    f.text(60, 400, 'N clients: N + 1 sockets in the server.', 14, ORANGE)
    f.text(60, 430, 'Bytes arrive in order, and none is lost.', 13)
    f.text(60, 454, 'The bytes are a stream: two send() calls can', 13)
    f.text(60, 478, 'arrive as one recv(), or one as two.', 13)
    f.text(60, 514, 'socket, bind, listen, accept / socket, connect', 12, GRAY)

    panel(f, 610, 80, 540, 470, 'DATAGRAM SOCKETS (UDP)', TEAL)
    f.rect(930, 130, 200, 250, TEAL, sw=2)
    f.text(1030, 138, 'SERVER', 15, TEAL, 'center')
    f.box(950, 254, 160, 40, 'one socket', TEAL, 13, sw=2, bg=WHITE)
    for i, col in enumerate(cols):
        y = 193 + i * 80
        tcircle(f, 666, y, 'C%d' % (i + 1), col, 20, 13)
        f.box(710, y - 17, 80, 34, 'socket', col, 13, sw=1)
        f.arrow([(794, y), (946, 262 + i * 12)], col, sw=2, start='arrow')
        envelope(f, 850, y - 30 + i * 8, col)
    f.text(630, 400, 'N clients: 1 socket in the server.', 14, TEAL)
    f.text(630, 430, 'Each message says where it comes from.', 13)
    f.text(630, 454, 'A message arrives whole, or not at all;', 13)
    f.text(630, 478, 'messages can be lost, or change order.', 13)
    f.text(630, 514, 'socket, bind / socket, then sendto and recvfrom', 12, GRAY)
    f.save(OUT + '/03-socket-ops/stream-vs-datagram')


# ----------------------------------------------------------------------------
# 04. Socket buffers
# ----------------------------------------------------------------------------

def send_recv():
    f = Fig('send-recv')
    f.text(40, 20, 'What send() and recv() do', 26)
    f.line([(40, 250), (1140, 250)], GRAY, sw=1, style='dashed')
    f.text(40, 226, 'user mode', 13, GRAY)
    f.text(40, 258, 'kernel mode', 13, GRAY)
    # sender
    f.rect(170, 90, 300, 130, BLUE, sw=2)
    f.text(320, 100, 'SENDER', 16, BLUE, 'center')
    f.text(190, 136, 'n = send(fd, data, 1024, 0);', 14)
    f.text(190, 170, 'data', 12, GRAY)
    cells(f, 240, 164, 6, 25, 26, BLUE)
    # receiver
    f.rect(710, 90, 300, 130, GREEN, sw=2)
    f.text(860, 100, 'RECEIVER', 16, GREEN, 'center')
    f.text(730, 136, 'n = recv(fd, data, 1024, 0);', 14)
    f.text(730, 170, 'data', 12, GRAY)
    cells(f, 780, 164, 6, 25, 26, GREEN, filled=[0, 1, 2])
    # buffers
    f.text(320, 362, 'send buffer of the sender\'s socket', 13, GRAPE, 'center')
    cells(f, 200, 316, 8, 30, 40, GRAPE, filled=[2, 3, 4, 5, 6, 7])
    f.text(860, 362, 'receive buffer of the receiver\'s socket', 13, GRAPE, 'center')
    cells(f, 740, 316, 8, 30, 40, GRAPE, filled=[0, 1, 2])
    f.arrow([(316, 194), (316, 312)], BLUE, sw=3)
    f.text(330, 256, '1. a copy in', 13, BLUE)
    f.arrow([(444, 336), (736, 336)], GRAPE, sw=3)
    f.text(590, 306, '2. the kernel', 13, GRAPE, 'center')
    f.text(590, 344, 'moves the bytes', 13, GRAPE, 'center')
    f.arrow([(820, 312), (820, 194)], GREEN, sw=3)
    f.text(834, 256, '3. a copy out', 13, GREEN)
    # the cases
    panel(f, 40, 420, 540, 200, 'send()', BLUE)
    f.text(60, 462, 'room in the buffer:', 14)
    f.text(560, 462, 'copies, returns how many bytes', 14, BLUE, 'right')
    f.text(60, 494, 'buffer full:', 14)
    f.text(560, 494, 'the caller sleeps until there is room', 14, RED, 'right')
    f.text(60, 526, 'the other end is closed:', 14)
    f.text(560, 526, 'error, and the signal SIGPIPE', 14, BLUE, 'right')
    f.text(60, 570, 'It can return less than it was asked to send.', 13, GRAY)
    panel(f, 600, 420, 540, 200, 'recv()', GREEN)
    f.text(620, 462, 'bytes in the buffer:', 14)
    f.text(1120, 462, 'copies, returns how many bytes', 14, GREEN, 'right')
    f.text(620, 494, 'buffer empty:', 14)
    f.text(1120, 494, 'the caller sleeps until bytes arrive', 14, RED, 'right')
    f.text(620, 526, 'empty, and the other end is closed:', 14)
    f.text(1120, 526, 'returns 0', 14, GREEN, 'right')
    f.text(620, 570, 'It returns what is there, up to what was asked for.', 13, GRAY)
    f.save(OUT + '/04-socket-buffers/send-recv')


def full_buffers():
    f = Fig('full-buffers')
    f.text(40, 20, 'A sender that nobody listens to', 26)
    tcircle(f, 110, 200, 'client', BLUE, 46, 14)
    tcircle(f, 1070, 200, 'server', ORANGE, 46, 14)
    f.text(110, 262, 'send(), send(), ...', 13, BLUE, 'center')
    f.text(1070, 262, 'does not call recv()', 13, ORANGE, 'center')
    f.text(390, 130, 'send buffer', 13, GRAPE, 'center')
    cells(f, 270, 156, 8, 30, 40, GRAPE)
    f.text(790, 130, 'receive buffer', 13, GRAPE, 'center')
    cells(f, 670, 156, 8, 30, 40, GRAPE)
    f.arrow([(160, 190), (266, 178)], BLUE, sw=3)
    f.arrow([(514, 176), (666, 176)], GRAPE, sw=3)
    f.arrow([(914, 178), (1020, 190)], GRAY, sw=2, style='dashed')
    f.text(390, 214, 'full', 14, RED, 'center')
    f.text(790, 214, 'full', 14, RED, 'center')
    f.box(40, 310, 330, 80, 'the next send() does not return:\nthe client sleeps inside it', RED, 14, sw=2)
    f.arrow([(110, 306), (110, 284)], RED, sw=2)
    f.box(410, 310, 340, 80, '95,232 bytes went in\nbefore the client stopped', GRAPE, 14, sw=1)
    f.box(790, 310, 350, 80, 'one recv() by the server\nmakes room, and wakes the client', GREEN, 14, sw=2)
    f.arrow([(1070, 306), (1070, 284)], GREEN, sw=2)
    note(f, 40, 420, 1100, [
        'Nobody wrote this waiting into the client or the server. The buffers have a size, and the kernel puts a sender',
        'to sleep when they are full: a fast sender is slowed down to the speed of its receiver, as with a full pipe.'])
    f.save(OUT + '/04-socket-buffers/full-buffers')


# ----------------------------------------------------------------------------
# 05. Multiple clients
# ----------------------------------------------------------------------------

def waiting_clients(f, x, y, n, color=GRAY):
    for k in range(n):
        tcircle(f, x, y + k * 34, 'c', color, 13, 11)


def serving():
    f = Fig('serving')
    f.text(40, 20, 'Three ways to serve many clients', 26)
    w = 360
    # serial
    x = 40
    panel(f, x, 80, w, 470, 'ONE AT A TIME', RED)
    tcircle(f, x + 60, 170, 'c', BLUE, 14, 11)
    waiting_clients(f, x + 60, 230, 3)
    f.text(x + 60, 336, 'wait', 12, GRAY, 'center')
    f.rect(x + 170, 130, 170, 230, RED[0], sw=2)
    f.text(x + 255, 138, 'SERVER', 14, RED, 'center')
    f.box(x + 190, 176, 130, 60, 'main thread:\nrecv, work, send', RED, 12, sw=1)
    f.arrow([(x + 76, 176), (x + 186, 200)], BLUE, sw=2, start='arrow')
    f.text(x + 255, 262, 'accept() is not', 12, GRAY, 'center')
    f.text(x + 255, 280, 'called until this', 12, GRAY, 'center')
    f.text(x + 255, 298, 'client is done', 12, GRAY, 'center')
    f.text(x + 20, 384, 'One slow client stops everybody.', 13)
    f.text(x + 20, 420, '20 clients: 2.01 s', 14, RED)
    f.text(x + 20, 446, '100 clients: 10.03 s', 14, RED)
    f.text(x + 20, 500, 'simple, and enough for one client', 12, GRAY)
    # one per connection
    x = 420
    panel(f, x, 80, w, 470, 'ONE THREAD OR PROCESS EACH', ORANGE)
    f.rect(x + 170, 130, 170, 230, ORANGE[0], sw=2)
    f.text(x + 255, 138, 'SERVER', 14, ORANGE, 'center')
    f.box(x + 190, 166, 130, 30, 'main: accept()', ORANGE, 12, sw=1, bg=WHITE)
    for k, col in enumerate([BLUE, GREEN, GRAPE, TEAL]):
        tcircle(f, x + 60, 196 + k * 40, 'c', col, 14, 11)
        f.box(x + 190, 206 + k * 36, 130, 28, 'thread %d' % (k + 1), col, 12, sw=1)
        f.arrow([(x + 76, 196 + k * 40), (x + 186, 220 + k * 36)], col, sw=2, start='arrow')
    f.text(x + 20, 384, 'A new thread for every connection.', 13)
    f.text(x + 20, 420, '20 clients: 0.10 s', 14, ORANGE)
    f.text(x + 20, 446, '100 clients: 0.12 s', 14, ORANGE)
    f.text(x + 20, 482, 'no limit: 10,000 clients are', 12, GRAY)
    f.text(x + 20, 500, '10,000 threads', 12, GRAY)
    # pool
    x = 800
    panel(f, x, 80, w, 470, 'A POOL OF WORKERS', GREEN)
    f.rect(x + 150, 130, 190, 230, GREEN[0], sw=2)
    f.text(x + 245, 138, 'SERVER', 14, GREEN, 'center')
    f.box(x + 160, 166, 80, 30, 'accept()', GREEN, 12, sw=1, bg=WHITE)
    f.text(x + 200, 268, 'queue', 12, GRAY, 'center')
    cells(f, x + 164, 232, 3, 24, 28, YELLOW, filled=[0, 1])
    f.arrow([(x + 200, 198), (x + 200, 228)], GREEN, sw=1)
    for k in range(4):
        f.box(x + 256, 170 + k * 44, 74, 34, 'worker', GREEN, 12, sw=1)
        f.arrow([(x + 238, 246), (x + 254, 187 + k * 44)], GREEN, sw=1)
    waiting_clients(f, x + 50, 170, 5, BLUE)
    f.arrow([(x + 68, 180), (x + 156, 180)], BLUE, sw=2)
    f.text(x + 20, 384, 'Four threads, made once, take', 13)
    f.text(x + 20, 404, 'connections from a queue.', 13)
    f.text(x + 20, 440, '20 clients: 0.50 s', 14, GREEN)
    f.text(x + 20, 466, '100 clients: 2.51 s', 14, GREEN)
    f.text(x + 20, 500, 'a known cost, and a known limit', 12, GRAY)
    note(f, 40, 580, 1120, [
        'Each request takes the server 100 ms. A thread that waits in recv() or works on a request serves only its own',
        'client, so a server needs as many flows of execution as the clients it wants to serve at the same time.'])
    f.save(OUT + '/05-multiple-clients/serving')


FIGURES = [storyline, one_port, pipes_vs_sockets, socket_structure, local_vs_network, client_server,
           sequence, stream_vs_datagram, send_recv, full_buffers, serving]


def copy_to_live():
    for part in sorted(os.listdir(FULL)):
        # Hand-drawn sketches kept beside the figures are not built here.
        if part == 'sketches':
            continue
        for name in sorted(os.listdir(os.path.join(FULL, part))):
            if name.endswith(('.svg', '.excalidraw')):
                os.makedirs(os.path.join(LIVE, part), exist_ok=True)
                shutil.copy(os.path.join(FULL, part, name), os.path.join(LIVE, part, name))


if __name__ == '__main__':
    for figure in FIGURES:
        figure()
    if OUT == FULL:
        copy_to_live()
