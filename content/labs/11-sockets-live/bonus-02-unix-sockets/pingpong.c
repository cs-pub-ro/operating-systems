// SPDX-License-Identifier: BSD-3-Clause

/*
 * Measure the time of a round trip through a socket: send a small message,
 * wait for the echo, and again, many times.
 *
 *     ./pingpong tcp <port> [count] [size]
 *     ./pingpong unix <path> [count] [size]
 *
 * Over TCP, it connects to the loopback address, 127.0.0.1.
 */

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

#define DEFAULT_COUNT	100000
#define DEFAULT_SIZE	64
#define MAX_SIZE	65536

/* Seconds since some fixed point in the past; only differences mean anything. */
static double now(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);

	return ts.tv_sec + ts.tv_nsec / 1e9;
}

/* Connect to `port` on the loopback address.  Returns the socket, or -1. */
static int connect_tcp(int port)
{
	struct sockaddr_in addr;
	int fd;

	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	addr.sin_port = htons(port);

	fd = socket(AF_INET, SOCK_STREAM, 0);
	if (fd < 0) {
		perror("socket");
		return -1;
	}

	if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
		perror("connect");
		close(fd);
		return -1;
	}

	return fd;
}

/* Connect to the UNIX socket at `path`.  Returns the socket, or -1. */
static int connect_unix(const char *path)
{
	struct sockaddr_un addr;

	memset(&addr, 0, sizeof(addr));
	addr.sun_family = AF_UNIX;
	if (strlen(path) >= sizeof(addr.sun_path)) {
		fprintf(stderr, "%s: the path is too long for a socket\n", path);
		return -1;
	}
	strcpy(addr.sun_path, path);

	/*
	 * TODO 3: a socket of the family AF_UNIX, and SOCK_STREAM, then
	 * connect() to `addr`.  Print the errors, with the path for connect():
	 * the server's file may be missing, or not writable by you.
	 */
	fprintf(stderr, "%s() is not written yet\n", __func__);

	return -1;
}

/* Receive exactly `len` bytes: a stream can return them in pieces. */
static int recv_all(int fd, char *buf, size_t len)
{
	size_t done = 0;
	ssize_t n;

	while (done < len) {
		n = recv(fd, buf + done, len - done, 0);
		if (n < 0 && errno == EINTR)
			continue;
		if (n <= 0)
			return -1;
		done += n;
	}

	return 0;
}

/* Send exactly `len` bytes. */
static int send_all(int fd, const char *buf, size_t len)
{
	size_t done = 0;
	ssize_t n;

	while (done < len) {
		n = send(fd, buf + done, len - done, MSG_NOSIGNAL);
		if (n < 0 && errno == EINTR)
			continue;
		if (n < 0)
			return -1;
		done += n;
	}

	return 0;
}

int main(int argc, char *argv[])
{
	static char out[MAX_SIZE], in[MAX_SIZE];
	long count = DEFAULT_COUNT, size = DEFAULT_SIZE, i;
	int fd, next;
	double start, elapsed;

	if (argc >= 3 && strcmp(argv[1], "tcp") == 0) {
		fd = connect_tcp(atoi(argv[2]));
		next = 3;
	} else if (argc >= 3 && strcmp(argv[1], "unix") == 0) {
		fd = connect_unix(argv[2]);
		next = 3;
	} else {
		fprintf(stderr,
			"Usage: %s tcp <port> [count] [size]\n"
			"       %s unix <path> [count] [size]\n",
			argv[0], argv[0]);
		exit(EXIT_FAILURE);
	}
	if (fd < 0)
		exit(EXIT_FAILURE);

	if (argc > next)
		count = atol(argv[next]);
	if (argc > next + 1)
		size = atol(argv[next + 1]);
	if (count < 1 || size < 1 || size > MAX_SIZE) {
		fprintf(stderr, "count must be positive, size from 1 to %d\n",
			MAX_SIZE);
		exit(EXIT_FAILURE);
	}

	memset(out, 'x', size);

	start = now();
	for (i = 0; i < count; i++) {
		if (send_all(fd, out, size) < 0 || recv_all(fd, in, size) < 0) {
			fprintf(stderr, "the connection failed after %ld\n", i);
			exit(EXIT_FAILURE);
		}
		if (memcmp(in, out, size) != 0) {
			fprintf(stderr, "round trip %ld: wrong data\n", i);
			exit(EXIT_FAILURE);
		}
	}
	elapsed = now() - start;

	printf("%s: %ld round trips of %ld bytes in %.3f s, %.1f us each\n",
	       argv[1], count, size, elapsed, elapsed / count * 1e6);

	close(fd);

	return 0;
}
