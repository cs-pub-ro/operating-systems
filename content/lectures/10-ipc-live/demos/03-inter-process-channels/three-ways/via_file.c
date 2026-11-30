// SPDX-License-Identifier: BSD-3-Clause

/*
 * Two processes that talk through a file.  The sender writes the message to
 * the file; the receiver reads the file.  Nothing tells the receiver when the
 * message is there, so it asks again and again.
 */

#include <fcntl.h>
#include <locale.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

#include "utils.h"
#include "three-ways.h"

static const char path[] = "channel.dat";

static void sender(void)
{
	ssize_t n;
	int fd;

	sender_works();

	fd = open(path, O_WRONLY);
	DIE(fd < 0, "open");
	n = write(fd, MESSAGE, MESSAGE_SIZE);
	DIE(n < 0, "write");
	close(fd);
}

int main(void)
{
	char buffer[MESSAGE_SIZE];
	unsigned long tries = 0;
	double start;
	ssize_t n;
	pid_t pid;
	int fd;

	setlocale(LC_NUMERIC, "");

	fd = open(path, O_RDONLY | O_CREAT | O_TRUNC, 0644);
	DIE(fd < 0, "open");

	pid = fork();
	DIE(pid < 0, "fork");
	if (pid == 0) {
		sender();
		return 0;
	}

	/*
	 * An empty file is not an error, and read() does not wait on a file:
	 * it returns 0, at once.  All the receiver can do is try again.
	 */
	start = wall_seconds();
	do {
		n = pread(fd, buffer, MESSAGE_SIZE, 0);
		DIE(n < 0, "pread");
		tries++;
	} while (n < (ssize_t)MESSAGE_SIZE);

	report("via_file", buffer, wall_seconds() - start, cpu_seconds(),
	       tries, "read calls");

	close(fd);
	wait(NULL);
	unlink(path);

	return 0;
}
