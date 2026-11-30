#!/usr/bin/env python3

"""Run grep, send it three lines, and print the ones it sends back."""

import subprocess
import sys


def main():
    with subprocess.Popen(["grep", "a"], stdin=subprocess.PIPE, stdout=subprocess.PIPE) as proc:
        proc.stdin.write(b"gimme banners\n")
        proc.stdin.write(b"leave now\n")
        proc.stdin.write(b"never return\n")
        proc.stdin.flush()
        input("Three lines sent to grep. Press ENTER to continue ... ")

        # Closing our end tells grep that there is nothing more to read.
        proc.stdin.close()
        for line in proc.stdout:
            print("grep sent back:", line.decode().rstrip())


if __name__ == "__main__":
    sys.exit(main())
