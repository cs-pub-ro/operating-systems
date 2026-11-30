#!/usr/bin/env python3

"""Run grep on a file, and count the lines it sends back."""

import subprocess
import sys


def main():
    with subprocess.Popen(["grep", "a", "/etc/passwd"], stdout=subprocess.PIPE) as proc:
        lines = proc.stdout.readlines()
        print(f"grep sent back {len(lines)} lines of /etc/passwd with an 'a' in them")
        input("Press ENTER to continue ... ")


if __name__ == "__main__":
    sys.exit(main())
