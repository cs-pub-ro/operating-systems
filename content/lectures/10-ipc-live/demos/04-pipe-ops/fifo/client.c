// SPDX-License-Identifier: BSD-3-Clause

/*
 * The client of a request and a reply through FIFOs.  It opens the two FIFOs
 * the server created, by name, sends a request on one and reads the reply
 * from the other.
 */

#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

#include "utils.h"
#include "fifo.h"

static const char request[] = "gogogo";

int main(void)
{
	char buffer[256];
	int request_fd;
	int reply_fd;
	ssize_t n;

	request_fd = open(TO_SERVER_PATH, O_WRONLY);
	DIE(request_fd < 0, "open");
	printf("[client] open(\"%s\", O_WRONLY) = %d\n", TO_SERVER_PATH,
	       request_fd);

	n = write(request_fd, request, sizeof(request));
	DIE(n < 0, "write");
	printf("[client] write(%d) = %zd: %s\n", request_fd, n, request);

	reply_fd = open(FROM_SERVER_PATH, O_RDONLY);
	DIE(reply_fd < 0, "open");
	printf("[client] open(\"%s\", O_RDONLY) = %d\n", FROM_SERVER_PATH,
	       reply_fd);

	n = read(reply_fd, buffer, sizeof(buffer));
	DIE(n < 0, "read");
	printf("[client] read(%d)  = %zd: %s\n", reply_fd, n, buffer);

	close(request_fd);
	close(reply_fd);

	return 0;
}
