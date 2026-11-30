// SPDX-License-Identifier: BSD-3-Clause

/*
 * A request and a reply between a parent and its child, through pipes.  A
 * pipe carries data one way, so there are two of them: one to the server and
 * one from it.  Each process closes the two ends that are not its own.
 */

#include <ctype.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

#include "utils.h"

#define READ_END	0
#define WRITE_END	1

static const char request[] = "gogogo";

static int to_server[2];
static int from_server[2];

/* The child: it sends a request and waits for the reply. */
static void run_client(void)
{
	char buffer[256];
	ssize_t n;

	close(to_server[READ_END]);
	close(from_server[WRITE_END]);

	n = write(to_server[WRITE_END], request, sizeof(request));
	DIE(n < 0, "write");
	printf("[client %d] write(%d) = %zd: %s\n", getpid(),
	       to_server[WRITE_END], n, request);

	n = read(from_server[READ_END], buffer, sizeof(buffer));
	DIE(n < 0, "read");
	printf("[client %d] read(%d)  = %zd: %s\n", getpid(),
	       from_server[READ_END], n, buffer);

	close(to_server[WRITE_END]);
	close(from_server[READ_END]);
}

/* The parent: it waits for a request and answers it, in capitals. */
static void run_server(void)
{
	char buffer[256];
	ssize_t n;
	ssize_t i;

	close(to_server[WRITE_END]);
	close(from_server[READ_END]);

	n = read(to_server[READ_END], buffer, sizeof(buffer));
	DIE(n < 0, "read");
	printf("[server %d] read(%d)  = %zd: %s\n", getpid(),
	       to_server[READ_END], n, buffer);

	for (i = 0; i < n; i++)
		buffer[i] = toupper(buffer[i]);

	n = write(from_server[WRITE_END], buffer, n);
	DIE(n < 0, "write");
	printf("[server %d] write(%d) = %zd: %s\n", getpid(),
	       from_server[WRITE_END], n, buffer);

	close(to_server[READ_END]);
	close(from_server[WRITE_END]);
}

int main(void)
{
	pid_t pid;
	int rc;

	setvbuf(stdout, NULL, _IOLBF, 0);

	rc = pipe(to_server);
	DIE(rc < 0, "pipe");
	printf("pipe() = read end %d, write end %d: to the server\n",
	       to_server[READ_END], to_server[WRITE_END]);

	rc = pipe(from_server);
	DIE(rc < 0, "pipe");
	printf("pipe() = read end %d, write end %d: from the server\n",
	       from_server[READ_END], from_server[WRITE_END]);

	/* The child gets a copy of the table, and so all four descriptors. */
	pid = fork();
	DIE(pid < 0, "fork");

	if (pid == 0) {
		run_client();
		return 0;
	}

	run_server();
	wait(NULL);

	return 0;
}
