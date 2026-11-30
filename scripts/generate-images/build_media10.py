#!/usr/bin/env python3
"""Build the lecture 10 figures: the storyline and the eleven content figures.

    ./build_media10.py            # into content/lectures/10-ipc-*/media
    ./build_media10.py out-dir    # somewhere else, to look before overwriting

Each figure is written as an .excalidraw file with its SVG beside it.  With no
argument, both files are also copied into the -live half, so that each half
carries its figures and their sources.
"""
import os
import shutil
import sys

from exlib import *

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FULL = os.path.join(ROOT, 'content', 'lectures', '10-ipc-full', 'media')
LIVE = os.path.join(ROOT, 'content', 'lectures', '10-ipc-live', 'media')
OUT = sys.argv[1] if len(sys.argv) > 1 else FULL

WHITE = '#ffffff'


def tcircle(f, cx, cy, label, color, r=13, size=10):
    f.circle(cx, cy, r, color, sw=1)
    f.ctext(cx, cy, label, size, color)


def disk(f, cx, cy, w, h, color, label=None, size=11):
    """A disk: a cylinder centred on (cx, cy)."""
    e = h * 0.28
    f.rect(cx - w / 2, cy - h / 2 + e / 2, w, h - e, color, sw=1, round=False)
    f.ellipse(cx - w / 2, cy + h / 2 - e, w, e, color, sw=1)
    f.ellipse(cx - w / 2, cy - h / 2, w, e, color, sw=1)
    if label:
        f.ctext(cx, cy + e / 4, label, size, color)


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


# ----------------------------------------------------------------------------
# The storyline
# ----------------------------------------------------------------------------

def p_hook(f, cx, cy, c):
    f.box(cx - 56, cy - 34, 46, 30, 'python', BLUE, 10, sw=1)
    f.box(cx + 10, cy - 34, 46, 30, 'grep', GREEN, 10, sw=1)
    f.arrow([(cx - 8, cy - 25), (cx + 8, cy - 25)], c, sw=1)
    f.arrow([(cx + 8, cy - 13), (cx - 8, cy - 13)], c, sw=1)
    f.ctext(cx, cy + 16, 'Popen(["grep", ...])', 10, c)
    f.ctext(cx, cy + 40, 'one line,', 10, GRAY)
    f.ctext(cx, cy + 54, 'two programs', 10, GRAY)


def p_recap(f, cx, cy, c):
    for i in range(5):
        y = cy - 52 + i * 20
        f.rect(cx - 50, y, 34, 20, c, sw=1, round=False)
        f.ctext(cx - 33, y + 10, str(i), 11, c)
    for i, col in [(0, GRAY), (3, ORANGE)]:
        y = cy - 42 + i * 20
        f.arrow([(cx - 14, y), (cx + 18, y)], col, sw=1)
        f.rect(cx + 20, y - 9, 34, 18, col, sw=1)
    f.ctext(cx + 18, cy + 40, 'channel', 9, ORANGE)
    f.ctext(cx, cy + 58, 'from lecture 09', 10, GRAY)


def p_block(f, cx, cy, c):
    cells(f, cx - 54, cy - 16, 6, 18, 22, c)
    f.arrow([(cx + 9, cy - 46), (cx + 9, cy - 20)], RED, sw=2)
    f.ctext(cx + 9, cy - 54, 'seek', 10, RED)
    disk(f, cx, cy + 30, 40, 26, c)
    f.ctext(cx, cy + 58, 'read it again', 10, GRAY)


def p_stream(f, cx, cy, c):
    f.arrow([(cx - 62, cy - 10), (cx - 40, cy - 10)], GREEN, sw=2)
    cells(f, cx - 36, cy - 21, 4, 18, 22, c, filled=[1, 2, 3])
    f.arrow([(cx + 40, cy - 10), (cx + 62, cy - 10)], ORANGE, sw=2)
    f.ctext(cx - 50, cy - 28, 'in', 10, GREEN)
    f.ctext(cx + 50, cy - 28, 'out', 10, ORANGE)
    f.ctext(cx, cy + 26, 'in order, once', 11, c)
    f.ctext(cx, cy + 48, 'no seek', 10, GRAY)


def p_ring(f, cx, cy, c):
    f.circle(cx, cy - 10, 34, c, sw=2)
    f.circle(cx, cy - 10, 16, c[0], bg=WHITE, sw=2)
    for dx, dy in [(0, -1), (1, 0), (0, 1), (-1, 0), (0.71, 0.71), (-0.71, 0.71), (0.71, -0.71), (-0.71, -0.71)]:
        f.line([(cx + dx * 16, cy - 10 + dy * 16), (cx + dx * 34, cy - 10 + dy * 34)], c, sw=1)
    f.ctext(cx, cy + 38, 'full: sender sleeps', 9, GRAY)
    f.ctext(cx, cy + 52, 'empty: receiver sleeps', 9, GRAY)


def p_who(f, cx, cy, c):
    tcircle(f, cx - 46, cy - 22, 'P1', BLUE, 13)
    disk(f, cx, cy - 22, 30, 26, TEAL)
    tcircle(f, cx + 46, cy - 22, 'P2', ORANGE, 13)
    f.arrow([(cx - 31, cy - 22), (cx - 18, cy - 22)], TEAL, sw=1)
    f.arrow([(cx + 31, cy - 22), (cx + 18, cy - 22)], TEAL, sw=1)
    f.ctext(cx + 46, cy - 46, '?', 14, c)
    f.ctext(cx, cy + 20, '9,158,420 reads', 11, c)
    f.ctext(cx, cy + 42, 'to get one message', 10, GRAY)


def p_endpoints(f, cx, cy, c):
    tcircle(f, cx - 50, cy - 16, 'P1', BLUE, 13)
    tcircle(f, cx + 50, cy - 16, 'P2', ORANGE, 13)
    cells(f, cx - 30, cy - 26, 4, 15, 20, c, filled=[1, 2])
    f.arrow([(cx - 36, cy - 16), (cx - 32, cy - 16)], c, sw=1)
    f.arrow([(cx + 32, cy - 16), (cx + 36, cy - 16)], c, sw=1)
    f.ctext(cx, cy - 40, 'kernel', 9, GRAY)
    f.ctext(cx, cy + 18, 'send, receive', 11, c)
    f.ctext(cx, cy + 40, '1 read, and a sleep', 10, GRAY)


def p_buffers(f, cx, cy, c):
    f.text(cx - 56, cy - 46, 'pipe', 10, ORANGE)
    cells(f, cx - 20, cy - 48, 4, 14, 16, ORANGE)
    f.arrow([(cx + 40, cy - 40), (cx + 58, cy - 40)], ORANGE, sw=1)
    f.text(cx - 56, cy - 4, 'socket', 10, c)
    for k in range(2):
        cells(f, cx - 8, cy - 16 + k * 22, 2, 12, 14, c)
        cells(f, cx + 28, cy - 16 + k * 22, 2, 12, 14, c)
    f.arrow([(cx + 17, cy - 9), (cx + 27, cy - 9)], c, sw=1)
    f.arrow([(cx + 27, cy + 13), (cx + 17, cy + 13)], c, sw=1)
    f.ctext(cx, cy + 46, 'one way, or both', 10, GRAY)


def p_find(f, cx, cy, c):
    f.box(cx - 52, cy - 46, 104, 24, 'inherited', ORANGE, 11, sw=1)
    f.box(cx - 52, cy - 14, 104, 24, 'a path:  /tmp/f', TEAL, 11, sw=1)
    f.box(cx - 52, cy + 18, 104, 24, 'address + port', VIOLET, 11, sw=1)
    f.ctext(cx, cy + 56, 'which channel?', 10, GRAY)


def p_ends(f, cx, cy, c):
    cells(f, cx - 30, cy - 36, 4, 15, 20, GRAY, filled=[])
    f.line([(cx - 52, cy - 36), (cx - 38, cy - 16)], c, sw=2)
    f.line([(cx - 38, cy - 36), (cx - 52, cy - 16)], c, sw=2)
    tcircle(f, cx + 50, cy - 26, 'P2', ORANGE, 13)
    f.ctext(cx, cy + 6, 'read() = 0', 11, c)
    f.ctext(cx, cy + 28, 'or SIGPIPE', 11, c)
    f.ctext(cx, cy + 52, 'close what you', 9, GRAY)
    f.ctext(cx, cy + 64, 'do not use', 9, GRAY)


def p_rewire(f, cx, cy, c):
    for i in range(4):
        y = cy - 50 + i * 20
        f.rect(cx - 54, y, 30, 20, BLUE, sw=1, round=False)
        f.ctext(cx - 39, y + 10, str(i), 11, BLUE)
    f.box(cx + 10, cy - 50, 46, 20, 'tty', GRAY, 10, sw=1)
    f.box(cx + 10, cy - 4, 46, 20, 'file', TEAL, 10, sw=1)
    f.arrow([(cx - 22, cy - 20), (cx + 8, cy + 2)], c, sw=2)
    f.arrow([(cx - 22, cy + 20), (cx + 8, cy + 10)], TEAL, sw=1)
    f.ctext(cx, cy + 40, 'dup2(3, 1)', 11, c)
    f.ctext(cx, cy + 58, '>  and  |', 11, GRAY)


def p_flag(f, cx, cy, c):
    f.line([(cx - 20, cy - 50), (cx - 20, cy + 50)], GRAY, sw=3)
    f.poly([(cx - 20, cy - 48), (cx + 40, cy - 30), (cx - 20, cy - 10)], c)
    f.ctext(cx + 16, cy + 14, 'a buffer,', 11, c)
    f.ctext(cx + 16, cy + 30, 'two ends,', 11, c)
    f.ctext(cx + 16, cy + 46, 'a table', 11, c)


STATIONS = [
    ('THE HOOK', 'one line of Python runs another program', ORANGE, p_hook),
    ('WHERE WE LEFT OFF', 'a number, a table, a channel', BLUE, p_recap),
    ('DATA THAT STAYS', 'a block channel: positions, and seek', TEAL, p_block),
    ('DATA THAT PASSES', 'a stream channel: in order, and once', GRAPE, p_stream),
    ('THE RING BUFFER', 'what a stream channel is made of', VIOLET, p_ring),
    ('WHO TELLS YOU?', 'talking through a file means asking again', RED, p_who),
    ('TWO ENDPOINTS', 'a channel between processes waits for you', GREEN, p_endpoints),
    ('ONE BUFFER, OR FOUR', 'a pipe goes one way, a socket both', GRAPE, p_buffers),
    ('FINDING THE OTHER END', 'inherited, a path, or an address', TEAL, p_find),
    ('WHEN AN END CLOSES', 'the other end is told, if you let it', RED, p_ends),
    ('REWIRING THE TABLE', 'redirection changes entries, not programs', BLUE, p_rewire),
    ('THE TAKEAWAY', 'a buffer, two ends, a table', ORANGE, p_flag),
]


def storyline():
    f = Fig('storyline-10')
    cxs = [170, 510, 850, 1190]
    cys = [200, 570, 940]
    R = 80
    f.text(680, 10, 'Inter-process communication -- the story', 34, INK, 'center')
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

def table(f, x, y, rows, w=130, h=34):
    """A descriptor table: rows are (number, what it leads to, colour)."""
    for i, (n, what, c) in enumerate(rows):
        f.rect(x, y + i * h, w, h, c, sw=1, round=False)
        f.text(x + 10, y + i * h + 8, n, 14, c)
        f.text(x + w - 10, y + i * h + 10, what, 12, c, 'right')


def popen():
    f = Fig('popen')
    f.text(40, 20, 'One line of Python, two processes, two pipes', 26)
    f.text(40, 62, 'proc = subprocess.Popen(["grep", "a"], stdin=subprocess.PIPE, stdout=subprocess.PIPE)', 15, INK)
    # the Python process and its table
    f.rect(40, 130, 170, 230, BLUE, sw=2)
    f.text(125, 140, 'PYTHON', 16, BLUE, 'center')
    f.text(56, 275, 'proc.stdin.write()', 12)
    f.text(56, 309, 'proc.stdout.read()', 12)
    f.text(305, 108, 'file descriptor table', 13, GRAY, 'center')
    table(f, 240, 130, [('0', 'terminal', GRAY), ('1', 'terminal', GRAY), ('2', 'terminal', GRAY),
                        ('3', '', GRAY), ('4', 'pipe 1', ORANGE), ('5', 'pipe 2', TEAL)])
    f.arrow([(214, 283), (236, 283)], BLUE, sw=1)
    f.arrow([(236, 317), (214, 317)], BLUE, sw=1)
    # the two pipes
    f.text(575, 108, 'in the kernel', 13, GRAY, 'center')
    f.text(575, 166, 'pipe 1', 14, ORANGE, 'center')
    cells(f, 475, 190, 8, 25, 34, ORANGE, filled=[2, 3, 4, 5])
    f.text(575, 266, 'pipe 2', 14, TEAL, 'center')
    cells(f, 475, 290, 8, 25, 34, TEAL, filled=[3, 4])
    # the grep process and its table
    f.text(845, 142, 'file descriptor table', 13, GRAY, 'center')
    table(f, 780, 164, [('0', 'pipe 1', ORANGE), ('1', 'pipe 2', TEAL), ('2', 'terminal', GRAY)])
    f.rect(940, 130, 150, 230, GREEN, sw=2)
    f.text(1015, 140, 'GREP', 16, GREEN, 'center')
    f.text(956, 173, 'read(0, ...)', 12)
    f.text(956, 207, 'write(1, ...)', 12)
    f.text(956, 272, 'the grep you', 12, GRAY)
    f.text(956, 290, 'run in a shell,', 12, GRAY)
    f.text(956, 308, 'unchanged', 12, GRAY)
    f.arrow([(914, 181), (936, 181)], GREEN, sw=1)
    f.arrow([(936, 215), (914, 215)], GREEN, sw=1)
    # the flow: Python -> pipe 1 -> grep -> pipe 2 -> Python
    f.arrow([(374, 283), (471, 212)], ORANGE, sw=2)
    f.arrow([(679, 204), (776, 182)], ORANGE, sw=2)
    f.arrow([(776, 218), (679, 300)], TEAL, sw=2)
    f.arrow([(471, 312), (374, 318)], TEAL, sw=2)
    f.text(440, 204, 'three lines', 12, ORANGE, 'right')
    f.text(742, 264, 'two lines', 12, TEAL)
    note(f, 40, 400, 1050, [
        'Two processes, each sealed in its own address space. What crosses from one to the other crosses through',
        'a pipe: a buffer that the kernel keeps, with an end in each table. Who made the pipes, and who put them at 0 and 1?'])
    f.save(OUT + '/00-pitch/popen')


# ----------------------------------------------------------------------------
# 01. Channels, where lecture 09 left them
# ----------------------------------------------------------------------------

def two_tables():
    f = Fig('two-tables')
    f.text(40, 20, 'Two processes, two tables, one channel between them', 26)
    f.line([(228, 76), (228, 410)], GRAY, sw=1, style='dashed')
    f.line([(872, 76), (872, 410)], GRAY, sw=1, style='dashed')
    f.text(216, 80, 'user mode', 13, GRAY, 'right')
    f.text(550, 80, 'kernel mode', 13, GRAY, 'center')
    f.text(884, 80, 'user mode', 13, GRAY)
    # process A
    f.rect(40, 130, 170, 200, BLUE, sw=2)
    f.text(125, 140, 'PROCESS A', 16, BLUE, 'center')
    f.text(56, 190, 'write(4, buf, n);', 13)
    f.text(56, 250, 'all it holds', 12, GRAY)
    f.text(56, 268, 'is a number', 12, GRAY)
    f.text(305, 108, 'table of A', 13, BLUE, 'center')
    table(f, 250, 130, [('0', '', BLUE), ('1', '', BLUE), ('2', '', BLUE), ('3', '', BLUE), ('4', '', BLUE)], w=110, h=40)
    # process B
    f.rect(890, 130, 170, 200, ORANGE, sw=2)
    f.text(975, 140, 'PROCESS B', 16, ORANGE, 'center')
    f.text(906, 190, 'read(3, buf, n);', 13)
    f.text(906, 250, 'all it holds', 12, GRAY)
    f.text(906, 268, 'is a number', 12, GRAY)
    f.text(795, 108, 'table of B', 13, ORANGE, 'center')
    table(f, 740, 130, [('0', '', ORANGE), ('1', '', ORANGE), ('2', '', ORANGE), ('3', '', ORANGE)], w=110, h=40)
    # channels
    f.text(550, 108, 'I/O channels', 13, GREEN, 'center')
    f.box(460, 132, 180, 44, 'to the terminal', GRAY, 13, sw=2)
    f.box(460, 226, 180, 44, 'to the file a.txt', TEAL, 13, sw=2)
    f.box(460, 320, 180, 44, 'a pipe', GREEN, 13, sw=2)
    # A's entries
    for i in range(3):
        f.arrow([(362, 150 + i * 40), (456, 146 + i * 6)], GRAY, sw=1)
    f.arrow([(362, 270), (456, 250)], TEAL, sw=1)
    f.arrow([(362, 310), (456, 340)], GREEN, sw=3)
    # B's entries
    for i in range(3):
        f.arrow([(738, 150 + i * 40), (644, 146 + i * 6)], GRAY, sw=1)
    f.arrow([(644, 342), (738, 272)], GREEN, sw=3)
    f.text(404, 344, 'write end', 12, GREEN, 'center')
    f.text(700, 326, 'read end', 12, GREEN, 'center')
    f.text(550, 384, 'one buffer, kept by the kernel', 12, GRAY, 'center')
    note(f, 40, 430, 1020, [
        'A descriptor is an index in the table of one process, and an entry points to a channel in the kernel.',
        'When entries of two tables lead to one channel, what A writes, B reads: the two processes communicate.'])
    f.save(OUT + '/01-channels/two-tables')


# ----------------------------------------------------------------------------
# 02. Stream and block channels
# ----------------------------------------------------------------------------

def stream_vs_block():
    f = Fig('stream-vs-block')
    f.text(40, 20, 'Block channels and stream channels', 26)
    panel(f, 40, 80, 480, 410, 'BLOCK CHANNEL', TEAL, 'the data stays, and every byte has a position')
    tcircle(f, 100, 224, 'P', BLUE, 26, 16)
    f.arrow([(130, 224), (176, 224)], TEAL, sw=3, start='arrow')
    cells(f, 180, 204, 8, 28, 40, TEAL)
    f.arrow([(306, 166), (306, 200)], RED, sw=2)
    f.text(306, 146, 'file pointer', 12, RED, 'center')
    f.arrow([(408, 224), (440, 224)], TEAL, sw=2, start='arrow')
    disk(f, 474, 224, 56, 60, TEAL, 'disk', 12)
    f.text(292, 250, 'a buffer that mirrors the device', 12, GRAY, 'center')
    f.text(60, 284, 'Reading and writing happen at the file pointer.', 13)
    f.text(60, 308, 'A seek moves it: any part, in any order, again.', 13)
    f.text(60, 332, 'The buffer is a copy of what is on the device,', 13)
    f.text(60, 356, 'and is kept in step with it.', 13)
    f.text(60, 402, 'regular files, directories,', 13, TEAL)
    f.text(60, 424, 'block devices: disks and partitions', 13, TEAL)
    f.text(60, 464, 'lecture 09', 12, GRAY)

    panel(f, 550, 80, 480, 410, 'STREAM CHANNEL', GRAPE, 'the data passes, in order, and once')
    tcircle(f, 610, 224, 'P1', BLUE, 26, 16)
    f.arrow([(640, 224), (676, 224)], GREEN, sw=3)
    cells(f, 680, 204, 8, 28, 40, GRAPE, filled=[3, 4, 5, 6])
    f.arrow([(908, 224), (944, 224)], ORANGE, sw=3)
    tcircle(f, 974, 224, 'P2', ORANGE, 26, 16)
    f.text(658, 188, 'send', 12, GREEN, 'center')
    f.text(926, 188, 'receive', 12, ORANGE, 'center')
    f.text(792, 250, 'a buffer that is the channel', 12, GRAY, 'center')
    f.text(570, 284, 'Sending puts bytes in at one end; receiving takes', 13)
    f.text(570, 308, 'them out at the other, in the order they came.', 13)
    f.text(570, 332, 'No positions and no seek: what was received is gone.', 13)
    f.text(570, 356, 'Nothing is stored behind the buffer.', 13)
    f.text(570, 402, 'pipes, FIFOs, sockets,', 13, GRAPE)
    f.text(570, 424, 'character devices: terminal, keyboard, serial line', 13, GRAPE)
    f.text(570, 464, 'this lecture, and lecture 11', 12, GRAY)
    f.text(40, 508, 'Lecture 09 named the two families by what is at the other end, file-like and socket-like. '
           'These names say how the data moves.', 14, GRAY)
    f.save(OUT + '/02-stream-block/stream-vs-block')


def ring_state(f, x, y, title, chars, filled, send, recv, count, color):
    W, H = 44, 44
    f.text(x, y, title, 14, color)
    cells(f, x, y + 62, 8, W, H, color, filled=filled, labels=chars, size=18)
    sx = x + send * W + W / 2
    rx = x + recv * W + W / 2
    f.text(sx, y + 24, 'send_index', 11, GREEN, 'center')
    f.arrow([(sx, y + 40), (sx, y + 58)], GREEN, sw=2)
    f.arrow([(rx, y + 128), (rx, y + 110)], ORANGE, sw=2)
    f.text(rx, y + 130, 'recv_index', 11, ORANGE, 'center')
    f.text(x + 8 * W + 20, y + 74, 'filled: %d' % count, 14, color)


def ring_buffer():
    f = Fig('ring-buffer')
    f.text(40, 20, 'A ring buffer: what a stream channel is made of', 26)
    code = ['struct ring_buffer {', '    char buffer[8];', '    size_t send_index;', '    size_t recv_index;',
            '    size_t filled;', '};']
    for i, line in enumerate(code):
        f.text(40, 84 + i * 22, line, 15)
    f.rect(40, 238, 200, 150, GREEN, sw=2)
    f.text(140, 246, 'send(c)', 15, GREEN, 'center')
    for i, line in enumerate(['while it is full: sleep', 'buffer[send_index] = c', 'advance send_index',
                              'filled++', 'wake the receiver']):
        f.text(54, 276 + i * 21, line, 12)
    f.rect(260, 238, 200, 150, ORANGE, sw=2)
    f.text(360, 246, 'recv()', 15, ORANGE, 'center')
    for i, line in enumerate(['while it is empty: sleep', 'c = buffer[recv_index]', 'advance recv_index',
                              'filled--', 'wake the sender']):
        f.text(274, 276 + i * 21, line, 12)
    f.text(40, 408, 'An index that reaches the end goes back to 0:', 13, GRAY)
    f.text(40, 428, 'index = (index + 1) % 8. Hence the name.', 13, GRAY)
    x = 540
    ring_state(f, x, 80, '1. eight bytes sent, none received: full', list('Hello, s'), range(8), 0, 0, 8, GRAPE)
    ring_state(f, x, 236, '2. one byte received: slot 0 is free again', list(' ello, s'), range(1, 8), 0, 1, 7, GRAPE)
    ring_state(f, x, 392, '3. one more sent: it goes in slot 0', list('tello, s'), range(8), 1, 1, 8, GRAPE)
    f.text(40, 480, 'The message of the demo is', 13, GRAY)
    f.text(40, 500, '"Hello, stream!", and the receiver', 13, GRAY)
    f.text(40, 520, 'gets it in order: the t waits its turn.', 13, GRAY)
    f.save(OUT + '/02-stream-block/ring-buffer')


# ----------------------------------------------------------------------------
# 03. Inter-process channels
# ----------------------------------------------------------------------------

def three_ways():
    f = Fig('three-ways')
    f.text(40, 20, 'One message, three ways to pass it', 26)
    f.text(40, 62, 'The sender needs a second before it has something to say. What does the receiver do meanwhile?', 14, GRAY)
    W = 340
    specs = [
        ('THROUGH A FILE', TEAL, ['read() on a file does not wait:', 'nothing there yet, so it returns 0.',
                                  'The receiver asks again.'], '9,158,420 read calls', '1.00 s of CPU'),
        ('THROUGH SHARED MEMORY', VIOLET, ['Memory does not wait either.', 'The receiver looks at a flag',
                                           'until the sender raises it.'], '2,021,910,147 looks', '1.00 s of CPU'),
        ('THROUGH A PIPE', GREEN, ['read() on an empty pipe sleeps.', 'The kernel wakes the receiver',
                                   'when the message is there.'], '1 read call', '0.00 s of CPU'),
    ]
    for k, (title, c, lines, big, cpu) in enumerate(specs):
        x = 40 + k * (W + 15)
        panel(f, x, 100, W, 380, title, c)
        tcircle(f, x + 56, 200, 'P1', BLUE, 24, 14)
        tcircle(f, x + W - 56, 200, 'P2', ORANGE, 24, 14)
        f.text(x + 56, 232, 'sender', 11, GRAY, 'center')
        f.text(x + W - 56, 232, 'receiver', 11, GRAY, 'center')
        if k == 0:
            disk(f, x + W / 2, 200, 70, 60, c, 'file', 13)
        elif k == 1:
            f.box(x + W / 2 - 50, 174, 100, 52, 'shared\npage', c, 12, sw=2)
        else:
            cells(f, x + W / 2 - 56, 182, 4, 28, 36, c, filled=[1, 2])
        f.arrow([(x + 84, 200), (x + W / 2 - 62, 200)], c, sw=2)
        if k == 2:
            f.arrow([(x + W / 2 + 62, 200), (x + W - 84, 200)], c, sw=2)
        else:
            f.arrow([(x + W - 84, 200), (x + W / 2 + 62, 200)], c, sw=2, style='dashed')
            f.text(x + W - 116, 158, 'there yet?', 11, c, 'center')
        for i, line in enumerate(lines):
            f.text(x + 20, 268 + i * 24, line, 13)
        f.text(x + W / 2, 366, big, 22, c, 'center')
        f.text(x + W / 2, 404, cpu, 16, c, 'center')
        f.text(x + W / 2, 438, 'for one message', 12, GRAY, 'center')
    note(f, 40, 500, 1050, [
        'The message arrives after one second in all three. What differs is who does the waiting: with a file or with',
        'memory the receiver has to, and burns a CPU doing it. With a channel made for processes, the kernel does.'])
    f.save(OUT + '/03-inter-process-channels/three-ways')


def send_receive():
    f = Fig('send-receive')
    f.text(40, 20, 'An inter-process channel: two endpoints and a buffer', 26)
    f.line([(40, 236), (1080, 236)], GRAY, sw=1, style='dashed')
    f.text(1080, 212, 'user mode', 13, GRAY, 'right')
    f.text(1080, 244, 'kernel mode', 13, GRAY, 'right')
    # the two processes
    f.rect(60, 90, 280, 120, BLUE, sw=2)
    f.text(200, 98, 'SENDER', 16, BLUE, 'center')
    f.text(80, 136, 'send(fd, data, n);', 14)
    f.text(80, 166, 'returns when the bytes are in the buffer', 12, GRAY)
    f.rect(700, 90, 300, 120, ORANGE, sw=2)
    f.text(850, 98, 'RECEIVER', 16, ORANGE, 'center')
    f.text(720, 136, 'n = receive(fd, buffer, size);', 14)
    f.text(720, 166, 'returns when there are bytes to return', 12, GRAY)
    # endpoints and buffer
    f.box(140, 290, 120, 46, 'endpoint', BLUE, 13, sw=2)
    f.box(790, 290, 120, 46, 'endpoint', ORANGE, 13, sw=2)
    cells(f, 365, 290, 8, 40, 46, GRAPE, filled=[2, 3, 4, 5])
    f.text(525, 262, 'ring buffer', 14, GRAPE, 'center')
    f.arrow([(200, 214), (200, 286)], BLUE, sw=2)
    f.text(212, 250, 'fd', 13, BLUE)
    f.arrow([(850, 286), (850, 214)], ORANGE, sw=2)
    f.text(862, 250, 'fd', 13, ORANGE)
    f.arrow([(264, 313), (361, 313)], GREEN, sw=3)
    f.text(312, 288, 'copy in', 12, GREEN, 'center')
    f.arrow([(689, 313), (786, 313)], ORANGE, sw=3)
    f.text(738, 288, 'copy out', 12, ORANGE, 'center')
    f.text(365, 348, 'full:', 14, RED)
    f.text(365, 372, 'the sender sleeps', 13)
    f.text(365, 392, 'until there is room', 13)
    f.text(685, 348, 'empty:', 14, RED, 'right')
    f.text(685, 372, 'the receiver sleeps', 13, INK, 'right')
    f.text(685, 392, 'until there is data', 13, INK, 'right')
    f.text(60, 350, 'send is spelled write()', 12, GRAY)
    f.text(60, 370, 'on a pipe, and send()', 12, GRAY)
    f.text(60, 390, 'on a socket', 12, GRAY)
    f.text(1000, 350, 'receive is spelled read()', 12, GRAY, 'right')
    f.text(1000, 370, 'on a pipe, and recv()', 12, GRAY, 'right')
    f.text(1000, 390, 'on a socket', 12, GRAY, 'right')
    note(f, 40, 432, 1040, [
        'The bytes are copied twice: from the sender into the kernel, and from the kernel into the receiver.',
        'The waiting and the waking are done by the kernel. Neither process looks at the buffer, or at the other process.'])
    f.save(OUT + '/03-inter-process-channels/send-receive')


# ----------------------------------------------------------------------------
# 04. Pipes and buffers
# ----------------------------------------------------------------------------

def pipe_vs_socket():
    f = Fig('pipe-vs-socket')
    f.text(40, 20, 'One buffer, or four', 26)
    panel(f, 40, 80, 480, 420, 'A PIPE: ONE BUFFER, ONE WAY', ORANGE)
    tcircle(f, 96, 170, 'P1', BLUE, 24, 14)
    cells(f, 180, 152, 8, 25, 36, ORANGE, filled=[3, 4, 5])
    tcircle(f, 464, 170, 'P2', GREEN, 24, 14)
    f.arrow([(124, 170), (176, 170)], ORANGE, sw=3)
    f.arrow([(384, 170), (436, 170)], ORANGE, sw=3)
    f.text(150, 136, 'write end', 12, ORANGE, 'center')
    f.text(410, 136, 'read end', 12, ORANGE, 'center')
    f.text(60, 222, 'What is written at one end is read at the other.', 13)
    f.text(60, 246, 'There is no way back through the same pipe.', 13)
    f.text(60, 296, 'For a request and a reply: two pipes', 13, ORANGE)
    tcircle(f, 96, 372, 'P1', BLUE, 24, 14)
    tcircle(f, 464, 372, 'P2', GREEN, 24, 14)
    cells(f, 180, 336, 8, 25, 26, ORANGE, filled=[4, 5])
    cells(f, 180, 382, 8, 25, 26, ORANGE, filled=[2, 3])
    f.arrow([(122, 362), (176, 350)], ORANGE, sw=2)
    f.arrow([(384, 350), (438, 362)], ORANGE, sw=2)
    f.arrow([(438, 382), (384, 394)], ORANGE, sw=2)
    f.arrow([(176, 394), (122, 382)], ORANGE, sw=2)
    f.text(60, 440, 'pipes and FIFOs', 13, ORANGE)
    f.text(60, 464, 'this lecture', 12, GRAY)

    panel(f, 550, 80, 520, 420, 'A PAIR OF SOCKETS: FOUR BUFFERS, BOTH WAYS', GRAPE)
    tcircle(f, 600, 230, 'P1', BLUE, 24, 14)
    tcircle(f, 1020, 230, 'P2', GREEN, 24, 14)
    for x, name in [(650, 'socket'), (850, 'socket')]:
        f.rect(x, 136, 120, 190, GRAPE[0], sw=2)
        f.text(x + 60, 142, name, 13, GRAPE, 'center')
    for x in [650, 850]:
        f.text(x + 60, 172, 'send buffer', 11, GRAY, 'center')
        cells(f, x + 12, 190, 4, 24, 26, GRAPE, filled=[1, 2])
        f.text(x + 60, 246, 'receive buffer', 11, GRAY, 'center')
        cells(f, x + 12, 264, 4, 24, 26, GRAPE, filled=[2])
    f.arrow([(772, 203), (848, 277)], GRAPE, sw=2)
    f.arrow([(848, 203), (772, 277)], GRAPE, sw=2)
    f.arrow([(626, 230), (648, 230)], GRAPE, sw=2, start='arrow')
    f.arrow([(972, 230), (994, 230)], GRAPE, sw=2, start='arrow')
    f.text(570, 346, 'Each end is a socket, with a buffer for what it sends', 13)
    f.text(570, 370, 'and a buffer for what it receives.', 13)
    f.text(570, 394, 'One channel carries both directions.', 13)
    f.text(570, 440, 'Unix sockets and network sockets', 13, GRAPE)
    f.text(570, 464, 'lecture 11', 12, GRAY)
    f.save(OUT + '/04-pipe-ops/pipe-vs-socket')


def attach():
    f = Fig('attach')
    f.text(40, 20, 'Creating a channel, and attaching to it', 26)
    heads = [(40, 'channel'), (220, 'one process creates it with'), (470, 'the other attaches with'),
             (700, 'and names it by'), (910, 'who can attach')]
    for x, h in heads:
        f.text(x, 76, h, 13, GRAY)
    f.line([(40, 100), (1280, 100)], GRAY, sw=1)
    rows = [
        ('pipe', ORANGE, 'pipe()', 'nothing: fork()', ('no name: it is inherited', ORANGE), 'a child, or a sibling'),
        ('FIFO', VIOLET, 'mkfifo(), open()', 'open()', ('a path', TEAL), 'any process on the machine'),
        ('Unix socket', GRAPE, 'socket(), bind(), listen()', 'socket(), connect()', ('a path', TEAL), 'any process on the machine'),
        ('network socket', RED, 'socket(), bind(), listen()', 'socket(), connect()', ('addresses and ports', RED), 'any process, on any machine'),
    ]
    y = 118
    for name, c, made, att, (how, hc), who in rows:
        f.box(40, y, 150, 40, name, c, 15, sw=2)
        f.text(220, y + 11, made, 14)
        f.text(470, y + 11, att, 14)
        f.box(700, y + 4, 180, 32, how, hc, 12, sw=1)
        f.text(910, y + 11, who, 14)
        y += 58
    f.line([(40, 224), (1280, 224)], GRAY, sw=1, style='dashed')
    f.text(1280, 198, 'one buffer', 13, ORANGE, 'right')
    f.text(1280, 232, 'four buffers', 13, GRAPE, 'right')
    note(f, 40, 366, 1240, [
        'The first process brings the channel, and its buffer, into existence. The second has to say which channel it means:',
        'it needs a name both of them know. The kind of name decides how far apart the two processes can be.'])
    f.save(OUT + '/04-pipe-ops/attach')


def pipe_ends():
    f = Fig('pipe-ends')
    f.text(40, 20, 'When an end of a pipe closes', 26)
    W = 340
    specs = [
        ('EVERY WRITE END IS CLOSED', GREEN, ['read() returns what is left in', 'the pipe, and after that 0.',
                                              'That 0 is how a reader learns', 'that the sender is done.']),
        ('A WRITE END IS STILL OPEN', RED, ['read() on the empty pipe sleeps:', 'more may come.',
                                            'If the open end is a copy the reader', 'forgot to close, it sleeps for ever.']),
        ('EVERY READ END IS CLOSED', VIOLET, ['write() has nobody to write for.', 'The writer is sent SIGPIPE, which',
                                              'ends it; if it ignores the signal,', 'write() fails with EPIPE.']),
    ]
    for k, (title, c, lines) in enumerate(specs):
        x = 40 + k * (W + 15)
        panel(f, x, 80, W, 370, title, c)
        wx, rx, cy = x + 52, x + W - 52, 206
        bx = x + W / 2 - 60
        if k == 0:
            f.circle(wx, cy, 24, GRAY[0], sw=1, style='dashed')
            f.ctext(wx, cy, 'gone', 11, GRAY)
            cells(f, bx, cy - 18, 4, 30, 36, c, filled=[2, 3], labels=['', '', 'b', 'c'])
            tcircle(f, rx, cy, 'P2', ORANGE, 24, 14)
            f.arrow([(bx + 124, cy), (rx - 28, cy)], c, sw=2)
            f.text(x + W / 2, cy + 40, 'writers: 0', 13, c, 'center')
        elif k == 1:
            f.circle(wx, cy, 24, GRAY[0], sw=1, style='dashed')
            f.ctext(wx, cy, 'gone', 11, GRAY)
            cells(f, bx, cy - 18, 4, 30, 36, c, filled=[])
            tcircle(f, rx, cy, 'P2', ORANGE, 24, 14)
            f.arrow([(bx + 124, cy), (rx - 28, cy)], c, sw=2, style='dashed')
            f.arrow([(rx - 8, cy - 26), (x + W / 2 + 40, cy - 50), (bx + 10, cy - 22)], c, sw=2, curve=True)
            f.text(x + W / 2 + 20, cy - 78, 'its own copy of the write end', 11, c, 'center')
            f.text(x + W / 2, cy + 40, 'writers: 1', 13, c, 'center')
        else:
            tcircle(f, wx, cy, 'P1', BLUE, 24, 14)
            cells(f, bx, cy - 18, 4, 30, 36, c, filled=[])
            f.circle(rx, cy, 24, GRAY[0], sw=1, style='dashed')
            f.ctext(rx, cy, 'gone', 11, GRAY)
            f.arrow([(wx + 28, cy), (bx - 4, cy)], c, sw=2)
            f.text(x + W / 2, cy + 40, 'readers: 0', 13, c, 'center')
        for i, line in enumerate(lines):
            f.text(x + 20, 290 + i * 24, line, 13)
    f.text(40 + W / 2, 412, 'pipe-ends, scenario 1', 12, GRAY, 'center')
    f.text(40 + W + 15 + W / 2, 412, 'pipe-ends, scenario 2', 12, GRAY, 'center')
    f.text(40 + 2 * (W + 15) + W / 2, 412, 'pipe-ends, scenarios 3 and 4', 12, GRAY, 'center')
    note(f, 40, 470, 1050, [
        'A pipe counts the descriptors open on each of its ends. After fork() there are two of each, one per process:',
        'each process closes the end it does not use, or the counts never reach zero.'])
    f.save(OUT + '/04-pipe-ops/pipe-ends')


# ----------------------------------------------------------------------------
# 05. Redirection
# ----------------------------------------------------------------------------

def redirection():
    f = Fig('redirection')
    f.text(40, 20, 'Redirection: ls > out.txt', 26)
    f.text(40, 62, 'What the shell does in the child it made for ls, before ls starts.', 14, GRAY)
    W = 340
    steps = [
        ('1. open("out.txt", ...) = 3', BLUE, [0, 0, 0, 1], None,
         ['A new channel, to the file.', 'It gets the lowest free entry.']),
        ('2. dup2(3, 1)', RED, [0, 1, 0, 1], 1,
         ['Entry 1 is made to point where', 'entry 3 points: two entries, one channel.']),
        ('3. close(3), then exec("ls")', GREEN, [0, 1, 0, None], 3,
         ['ls writes to descriptor 1, as always.', 'The bytes land in the file.']),
    ]
    for k, (title, c, targets, changed, lines) in enumerate(steps):
        x = 40 + k * (W + 15)
        panel(f, x, 100, W, 340, title, c)
        f.text(x + 50, 152, 'table', 12, GRAY, 'center')
        f.box(x + 170, 186, 150, 40, 'to the terminal', GRAY, 12, sw=2)
        f.box(x + 170, 286, 150, 40, 'to out.txt', TEAL, 12, sw=2)
        for i, t in enumerate(targets):
            y = 174 + i * 40
            col = RED if i == changed else BLUE
            f.rect(x + 20, y, 60, 40, col, sw=2 if i == changed else 1, round=False)
            f.text(x + 32, y + 11, str(i), 14, col)
            if t is None:
                f.text(x + 92, y + 12, 'free', 12, GRAY)
            elif t == 0:
                f.arrow([(x + 82, y + 20), (x + 166, 200 + i * 4)], GRAY, sw=1)
            else:
                f.arrow([(x + 82, y + 20), (x + 166, 300 + i * 3)], TEAL, sw=3 if i == 1 else 1)
        for i, line in enumerate(lines):
            f.text(x + 20, 362 + i * 24, line, 13)
    note(f, 40, 460, 1050, [
        'Redirection changes the table and never the program. The table is copied by fork() and kept across exec(),',
        'so the shell can prepare it in the child, with its own code, and then hand the process over to ls.'])
    f.save(OUT + '/05-redirect/redirection')


def pipe_operator():
    f = Fig('pipe-operator')
    f.text(40, 20, 'The pipe operator: ./writer | ./reader', 26)
    CW, CH = 54, 36
    xs = [260, 570, 880]
    heads = [('the shell', GRAY), ('first child', GREEN), ('second child', ORANGE)]
    for x, (h, c) in zip(xs, heads):
        f.text(x + 2.5 * CW, 70, h, 15, c, 'center')
        for i in range(5):
            f.text(x + i * CW + CW / 2, 96, str(i), 12, GRAY, 'center')
    T, R, Wr, N = 'tty', 'pipe r', 'pipe w', None
    steps = [
        ('1. pipe()', 'one pipe, two entries', [[T, T, T, R, Wr], None, None]),
        ('2. fork(), twice', 'each child gets a copy', [[T, T, T, R, Wr], [T, T, T, R, Wr], [T, T, T, R, Wr]]),
        ('3. dup2(), close()', 'each process keeps one end,\nor none', [[T, T, T, N, N], [T, Wr, T, N, N], [R, T, T, N, N]]),
        ('4. exec()', 'the programs start', [[T, T, T, N, N], [T, Wr, T, N, N], [R, T, T, N, N]]),
    ]
    colors = {T: GRAY, R: TEAL, Wr: ORANGE}
    y = 120
    for title, sub, tables in steps:
        f.text(40, y + 2, title, 16)
        f.text(40, y + 26, sub, 12, GRAY)
        for x, row in zip(xs, tables):
            if row is None:
                f.text(x + 2.5 * CW, y + 10, 'not made yet', 12, GRAY, 'center')
                continue
            for i, what in enumerate(row):
                if what is None:
                    f.rect(x + i * CW, y, CW, CH, GRAY[0], bg=WHITE, sw=1, style='dashed', round=False)
                else:
                    f.rect(x + i * CW, y, CW, CH, colors[what], sw=1, round=False)
                    f.ctext(x + i * CW + CW / 2, y + CH / 2, what, 12, colors[what])
        y += 78
    f.text(xs[0] + 2.5 * CW, y - 30, 'waits for both', 12, GRAY, 'center')
    f.text(xs[1] + 2.5 * CW, y - 30, './writer: write(1, ...)', 13, GREEN, 'center')
    f.text(xs[2] + 2.5 * CW, y - 30, './reader: read(0, ...)', 13, ORANGE, 'center')
    # the result
    tcircle(f, 420, 470, 'writer', GREEN, 34, 13)
    cells(f, 530, 450, 8, 28, 40, ORANGE, filled=[3, 4, 5])
    tcircle(f, 864, 470, 'reader', ORANGE, 34, 13)
    f.arrow([(458, 470), (526, 470)], ORANGE, sw=3)
    f.arrow([(758, 470), (826, 470)], TEAL, sw=3)
    f.text(492, 444, '1', 14, ORANGE, 'center')
    f.text(792, 444, '0', 14, TEAL, 'center')
    f.text(40, 452, 'What is left:', 14)
    f.text(40, 476, 'two programs and a pipe', 12, GRAY)
    note(f, 40, 530, 1110, [
        'Neither program has a line about pipes. The shell made the pipe, copied it into two children with fork(),',
        'moved one end to entry 1 or 0 in each, and closed every other copy: its own two included.'])
    f.save(OUT + '/05-redirect/pipe-operator')


FIGURES = [storyline, popen, two_tables, stream_vs_block, ring_buffer, three_ways, send_receive,
           pipe_vs_socket, attach, pipe_ends, redirection, pipe_operator]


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
