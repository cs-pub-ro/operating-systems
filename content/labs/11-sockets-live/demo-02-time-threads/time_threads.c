// SPDX-License-Identifier: BSD-3-Clause

/*
 * A TCP server that sends the time to each of its clients once a second,
 * until the client leaves.  Each connection has a thread of its own.
 *
 *     ./time_threads [port]
 *     nc localhost 5000
 */

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#define DEFAULT_PORT	5000
#define BACKLOG		10
#define LINE_LEN	64

/* The port in `arg`, from 0 to 65535, or -1 if it is not one. */
static int parse_port(const char *arg)
{
	char *end;
	long port = strtol(arg, &end, 10);

	if (*arg == '\0' || *end != '\0' || port < 0 || port > 65535)
		return -1;

	return port;
}

/*
 * A socket that listens on `port`, on every address of the machine: the
 * calls of the first demo.  Returns the socket, or -1.
 */
static int listen_tcp(int port)
{
	struct sockaddr_in addr;
	socklen_t len = sizeof(addr);
	int fd, on = 1;

	fd = socket(AF_INET, SOCK_STREAM, 0);
	if (fd < 0) {
		perror("socket");
		return -1;
	}

	if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on)) < 0) {
		perror("setsockopt");
		goto fail;
	}

	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	addr.sin_port = htons(port);

	if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
		perror("bind");
		goto fail;
	}
	if (listen(fd, BACKLOG) < 0) {
		perror("listen");
		goto fail;
	}

	if (getsockname(fd, (struct sockaddr *)&addr, &len) == 0)
		fprintf(stderr, "[server] listening on port %d\n",
			ntohs(addr.sin_port));

	return fd;

fail:
	close(fd);
	return -1;
}

/* Put the current time, as one line of text, in `buf`. */
static size_t format_time(char *buf, size_t size)
{
	time_t now = time(NULL);
	struct tm tm;

	localtime_r(&now, &tm);

	return strftime(buf, size, "%Y-%m-%d %H:%M:%S\n", &tm);
}

/*
 * What each thread runs: send the time once a second, until a send()
 * fails because the client has gone.
 */
static void *serve(void *arg)
{
	char line[LINE_LEN];
	int fd = *(int *)arg;
	size_t len;

	/*
	 * TODO 4: `arg` points to memory that main() allocated for this
	 * thread only (TODO 1).  The thread has its copy of the socket
	 * number now: free() it.
	 */

	fprintf(stderr, "[thread] serving socket %d\n", fd);

	for (;;) {
		len = format_time(line, sizeof(line));

		/*
		 * TODO 5: a send() to a client that has closed raises SIGPIPE,
		 * which ends the whole process, with every other client in it.
		 * Pass MSG_NOSIGNAL in the flags: send() then fails with EPIPE,
		 * and only this thread ends.
		 */
		if (send(fd, line, len, 0) < 0) {
			fprintf(stderr, "[thread] socket %d: %s\n",
				fd, strerror(errno));
			break;
		}

		sleep(1);
	}

	close(fd);

	return NULL;
}

int main(int argc, char *argv[])
{
	int listen_fd, fd, port = DEFAULT_PORT;

	if (argc == 2)
		port = parse_port(argv[1]);
	if (argc > 2 || port < 0) {
		fprintf(stderr, "Usage: %s [port]\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	listen_fd = listen_tcp(port);
	if (listen_fd < 0)
		exit(EXIT_FAILURE);

	for (;;) {
		fd = accept(listen_fd, NULL, NULL);
		if (fd < 0) {
			perror("accept");
			continue;
		}

		/*
		 * Until TODO 2 is done, the main thread serves the client
		 * itself, and the next client waits for this one to leave.
		 */
		serve(&fd);

		/*
		 * TODO 1: give the thread the socket number in memory of its
		 * own: malloc() an int and store `fd` in it.  The address of
		 * `fd` would be shared by all the threads, and the next
		 * accept() overwrites it, maybe before the thread has read it.
		 */

		/*
		 * TODO 2: replace the call to serve() above with a thread that
		 * runs serve(), with pthread_create(), and the int of TODO 1 as
		 * its argument.  pthread_create() returns an error number; on
		 * an error, print it with strerror(), free the int and close
		 * the socket.
		 */

		/*
		 * TODO 3: nobody waits for the thread with pthread_join().
		 * Detach it, with pthread_detach(), and its resources are
		 * released as soon as it returns.
		 */
	}

	return 0;
}
