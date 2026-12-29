// SPDX-License-Identifier: BSD-3-Clause

/*
 * A TCP echo server: it sends back to each client what the client sends,
 * and prints it too, until the client closes the connection.  It serves
 * one client at a time.
 *
 * `kill -USR1 <pid>` makes it print how many bytes it has echoed.  The
 * signal interrupts the system call the server is waiting in, which then
 * fails with EINTR, or returns fewer bytes than asked for.
 *
 *     ./echo_server [port]
 *     nc localhost 5000
 */

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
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

/* Bytes echoed since the server started. */
static unsigned long long echoed;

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
		fprintf(stderr, "[server] %llu bytes echoed\n", echoed);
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
 * A socket that listens on `port`, on every address of the machine: the
 * calls of the first demo.  Returns the socket, or -1.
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
 * Send all `len` bytes at `buf`.  Returns 0, or -1 if the connection
 * failed.
 *
 * TODO 1: this version calls send() once.  send() returns how many bytes
 * it took, which can be fewer than `len`.  Call it until all the bytes
 * are sent, each time with the bytes that are left.  Two more things:
 *   - pass MSG_NOSIGNAL in the flags: a client that has left makes send()
 *     fail with EPIPE, and does not end the server with SIGPIPE;
 *   - a send() that SIGUSR1 interrupts before it has sent anything fails
 *     with EINTR.  That is not an error: call check_report(), and go on.
 */
static int send_all(int fd, const char *buf, size_t len)
{
	if (send(fd, buf, len, 0) < 0)
		return -1;

	return 0;
}

/*
 * Echo what the client sends, until it closes the connection.
 *
 * TODO 2: replace the body of this function.  In a loop:
 *   - recv() up to BUFFER_SIZE bytes into a buffer;
 *   - if it fails with EINTR, call check_report() and go on; on any other
 *     error, print it and stop;
 *   - if it returns 0, the client has closed its side: stop;
 *   - print the bytes on the standard output, with fwrite(), and fflush();
 *   - send them back with send_all();
 *   - add their number to `echoed`.
 */
static void serve(int fd)
{
	static const char message[] = "this server does not echo yet\n";

	if (send_all(fd, message, strlen(message)) < 0)
		perror("send");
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

		fprintf(stderr, "[server] client on socket %d\n", fd);
		serve(fd);
		close(fd);
		fprintf(stderr, "[server] socket %d closed\n", fd);
	}

	return 0;
}
