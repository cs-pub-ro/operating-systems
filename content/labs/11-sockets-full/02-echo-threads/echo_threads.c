// SPDX-License-Identifier: BSD-3-Clause

/*
 * A TCP echo server that serves several clients at the same time, with one
 * thread for each connection.  It sends back to each client what the client
 * sends, and prints it too, until the client closes the connection.
 *
 * `kill -USR1 <pid>` makes it print how many bytes it has echoed.  The
 * signal interrupts the system call the server is waiting in, which then
 * fails with EINTR, or returns fewer bytes than asked for.
 *
 *     ./echo_threads [port]
 *     nc localhost 5000
 */

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define DEFAULT_PORT	5000
#define BACKLOG		10
#define BUFFER_SIZE	4096

/* Set by the handler of SIGUSR1, cleared by check_report(). */
static volatile sig_atomic_t report_requested;

/*
 * Bytes echoed since the server started, by all the threads.  _Atomic makes
 * `echoed += n` one indivisible operation: no lock is needed for it.
 */
static _Atomic unsigned long long echoed;

static void on_sigusr1(int signo)
{
	(void)signo;
	report_requested = 1;
}

/*
 * Install the handler of SIGUSR1.  sa_flags is 0, without SA_RESTART: a
 * system call that the signal interrupts does not start again by itself.
 * It returns to the program, with EINTR or with what it has done so far.
 */
static void install_handler(void)
{
	struct sigaction sa;

	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = on_sigusr1;
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = 0;

	if (sigaction(SIGUSR1, &sa, NULL) < 0) {
		perror("sigaction");
		exit(EXIT_FAILURE);
	}
}

/* Print the report, if SIGUSR1 has asked for one since the last time. */
static void check_report(void)
{
	if (report_requested) {
		report_requested = 0;
		fprintf(stderr, "[server] %llu bytes echoed\n",
			(unsigned long long)echoed);
	}
}

/* The port in `arg`, from 0 to 65535, or -1 if it is not one. */
static int parse_port(const char *arg)
{
	char *end;
	long port = strtol(arg, &end, 10);

	if (*arg == '\0' || *end != '\0' || port < 0 || port > 65535)
		return -1;

	return port;
}

/* Print the port that `fd` is bound to: with port 0, the kernel picks it. */
static void report_port(int fd)
{
	struct sockaddr_in addr;
	socklen_t len = sizeof(addr);

	if (getsockname(fd, (struct sockaddr *)&addr, &len) == 0)
		fprintf(stderr, "[server] listening on port %d\n",
			ntohs(addr.sin_port));
}

/*
 * A socket that listens on `port`, on every address of the machine.
 * Returns the socket, or -1.
 */
static int listen_tcp(int port)
{
	struct sockaddr_in addr;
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

	return fd;

fail:
	close(fd);
	return -1;
}

/*
 * Send all `len` bytes at `buf`, in as many calls as it takes.  A send()
 * that a signal interrupts returns the bytes it had copied, or fails with
 * EINTR if it had copied none; neither is an error.
 *
 * Returns 0, or -1 if the connection failed.
 */
static int send_all(int fd, const char *buf, size_t len)
{
	size_t done = 0;
	ssize_t n;

	while (done < len) {
		/* MSG_NOSIGNAL: a client that has left gives EPIPE. */
		n = send(fd, buf + done, len - done, MSG_NOSIGNAL);
		if (n < 0) {
			if (errno == EINTR) {
				check_report();
				continue;
			}
			return -1;
		}
		done += n;
	}

	return 0;
}

/* Echo what the client sends, until it closes the connection. */
static void serve(int fd)
{
	char buf[BUFFER_SIZE];
	ssize_t n;

	for (;;) {
		n = recv(fd, buf, sizeof(buf), 0);
		if (n < 0) {
			if (errno == EINTR) {
				check_report();
				continue;
			}
			perror("recv");
			break;
		}

		/* 0: the client has closed its side; nothing more will come. */
		if (n == 0)
			break;

		fwrite(buf, 1, n, stdout);
		fflush(stdout);

		if (send_all(fd, buf, n) < 0) {
			perror("send");
			break;
		}
		echoed += n;
	}
}

/* What each thread runs: one connection, from start to end. */
static void *connection(void *arg)
{
	int fd = *(int *)arg;

	free(arg);

	fprintf(stderr, "[server] client on socket %d\n", fd);
	serve(fd);
	close(fd);
	fprintf(stderr, "[server] socket %d closed\n", fd);

	return NULL;
}

int main(int argc, char *argv[])
{
	int listen_fd, fd, port = DEFAULT_PORT, rc;
	pthread_t thread;
	int *arg;

	if (argc == 2)
		port = parse_port(argv[1]);
	if (argc > 2 || port < 0) {
		fprintf(stderr, "Usage: %s [port]\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	install_handler();

	listen_fd = listen_tcp(port);
	if (listen_fd < 0)
		exit(EXIT_FAILURE);
	report_port(listen_fd);

	for (;;) {
		fd = accept(listen_fd, NULL, NULL);
		if (fd < 0) {
			if (errno == EINTR) {
				check_report();
				continue;
			}
			perror("accept");
			continue;
		}

		/* The socket number, in memory that belongs to the thread. */
		arg = malloc(sizeof(*arg));
		if (arg == NULL) {
			perror("malloc");
			close(fd);
			continue;
		}
		*arg = fd;

		rc = pthread_create(&thread, NULL, connection, arg);
		if (rc != 0) {
			fprintf(stderr, "pthread_create: %s\n", strerror(rc));
			free(arg);
			close(fd);
			continue;
		}

		/* Nobody joins it: its resources go when it returns. */
		pthread_detach(thread);
	}

	return 0;
}
