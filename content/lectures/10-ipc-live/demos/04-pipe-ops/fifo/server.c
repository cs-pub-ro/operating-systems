// SPDX-License-Identifier: BSD-3-Clause

/*
 * The server of a request and a reply through FIFOs.  A FIFO carries data
 * one way, as a pipe does, so there are two of them.  The server creates
 * both, waits for a request on one and answers on the other, in capitals.
 *
 * The client is another program, started by somebody else: all the two have
 * in common is the two names.
 */

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

#include "utils.h"
#include "fifo.h"

static void create_fifo(const char *path)
{
	int rc;

	rc = mkfifo(path, 0644);
	DIE(rc < 0 && errno != EEXIST, "mkfifo");
	printf("[server] mkfifo(\"%s\") done\n", path);
}

int main(void)
{
	char buffer[256];
	int request_fd;
	int reply_fd;
	ssize_t n;
	ssize_t i;

	create_fifo(TO_SERVER_PATH);
	create_fifo(FROM_SERVER_PATH);

	/* Opening for reading waits until a client opens for writing. */
	printf("[server] open(\"%s\", O_RDONLY) ...\n", TO_SERVER_PATH);
	request_fd = open(TO_SERVER_PATH, O_RDONLY);
	DIE(request_fd < 0, "open");
	printf("[server] open(\"%s\", O_RDONLY) = %d\n", TO_SERVER_PATH,
	       request_fd);

	n = read(request_fd, buffer, sizeof(buffer));
	DIE(n < 0, "read");
	printf("[server] read(%d)  = %zd: %s\n", request_fd, n, buffer);

	for (i = 0; i < n; i++)
		buffer[i] = toupper(buffer[i]);

	/* Opening for writing waits until the client opens for reading. */
	reply_fd = open(FROM_SERVER_PATH, O_WRONLY);
	DIE(reply_fd < 0, "open");
	printf("[server] open(\"%s\", O_WRONLY) = %d\n", FROM_SERVER_PATH,
	       reply_fd);

	n = write(reply_fd, buffer, n);
	DIE(n < 0, "write");
	printf("[server] write(%d) = %zd: %s\n", reply_fd, n, buffer);

	close(request_fd);
	close(reply_fd);

	return 0;
}
