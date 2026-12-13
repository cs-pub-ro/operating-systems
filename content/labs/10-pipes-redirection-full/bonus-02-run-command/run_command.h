/* SPDX-License-Identifier: BSD-3-Clause */

/*
 * Run a command and read what it prints, or write what it reads, with no
 * shell in between.
 */

#ifndef RUN_COMMAND_H
#define RUN_COMMAND_H

#include <sys/types.h>

/*
 * Start the command argv[0] with the arguments in argv, which ends with a
 * NULL pointer, as for execvp().
 *
 * `mode` is "r" to read the standard output of the command, or "w" to write
 * to its standard input.
 *
 * Returns a file descriptor for read() or for write(), and stores the
 * process ID of the command in `*pid`.  Returns -1 if the command could not
 * be started.
 */
int run_command(char *const argv[], const char *mode, pid_t *pid);

/*
 * Close the descriptor that run_command() returned, and wait for the
 * command.
 *
 * Returns the exit status of the command, 128 + the signal number if a
 * signal ended it, or -1.
 */
int wait_command(int fd, pid_t pid);

#endif
