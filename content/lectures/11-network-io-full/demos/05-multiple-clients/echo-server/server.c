// SPDX-License-Identifier: BSD-3-Clause

/*
 * An echo server, with four ways of serving its clients.
 *
 *     ./server serial       one client at a time, in the main thread
 *     ./server processes    a new process for each connection
 *     ./server threads      a new thread for each connection
 *     ./server pool         four threads, created at the start
 *
 * Whatever a client sends, the server sends back, until the client closes
 * the connection.  Each message takes the server 100 ms to "process": a
 * sleep that stands for the work a real server does for a request.
 * Stop the server with Ctrl+C.
 */

#include <arpa/inet.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "utils.h"

#define PORT		4242
#define BACKLOG		128
#define WORK_USECONDS	100000
#define POOL_SIZE	4
#define QUEUE_SIZE	16

/* Serve one connection until the client closes it. */
static void handle_connection(int fd, const char *who)
{
	char buffer[256];
	ssize_t n;

	printf("[%s] serving descriptor %d\n", who, fd);

	while (1) {
		n = recv(fd, buffer, sizeof(buffer), 0);
		if (n <= 0)
			break;

		/* The work done for a request. */
		usleep(WORK_USECONDS);

		n = send(fd, buffer, n, 0);
		if (n < 0)
			break;
	}

	printf("[%s] descriptor %d: the client is gone\n", who, fd);
	close(fd);
}

/*
 * The queue of the pool: connections accepted by the main thread and not
 * yet taken by a worker.  It is the ring buffer of lecture 10, with
 * descriptors in it instead of bytes.
 */
static int queue[QUEUE_SIZE];
static int queue_put_index;
static int queue_get_index;
static int queue_count;
static pthread_mutex_t queue_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t queue_not_empty = PTHREAD_COND_INITIALIZER;
static pthread_cond_t queue_not_full = PTHREAD_COND_INITIALIZER;

static void queue_put(int fd)
{
	pthread_mutex_lock(&queue_lock);
	while (queue_count == QUEUE_SIZE)
		pthread_cond_wait(&queue_not_full, &queue_lock);
	queue[queue_put_index] = fd;
	queue_put_index = (queue_put_index + 1) % QUEUE_SIZE;
	queue_count++;
	pthread_cond_signal(&queue_not_empty);
	pthread_mutex_unlock(&queue_lock);
}

static int queue_get(void)
{
	int fd;

	pthread_mutex_lock(&queue_lock);
	while (queue_count == 0)
		pthread_cond_wait(&queue_not_empty, &queue_lock);
	fd = queue[queue_get_index];
	queue_get_index = (queue_get_index + 1) % QUEUE_SIZE;
	queue_count--;
	pthread_cond_signal(&queue_not_full);
	pthread_mutex_unlock(&queue_lock);

	return fd;
}

static void *pool_worker(void *arg)
{
	char who[32];

	snprintf(who, sizeof(who), "worker %ld", (long)arg);

	while (1)
		handle_connection(queue_get(), who);

	return NULL;
}

static void *connection_thread(void *arg)
{
	static long count;
	char who[32];

	snprintf(who, sizeof(who), "thread %ld",
		 __sync_add_and_fetch(&count, 1));
	handle_connection((int)(intptr_t)arg, who);

	return NULL;
}

static int create_listener(void)
{
	struct sockaddr_in address;
	int listen_fd;
	int on = 1;
	int rc;

	listen_fd = socket(AF_INET, SOCK_STREAM, 0);
	DIE(listen_fd < 0, "socket");

	rc = setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
	DIE(rc < 0, "setsockopt");

	memset(&address, 0, sizeof(address));
	address.sin_family = AF_INET;
	address.sin_port = htons(PORT);
	address.sin_addr.s_addr = htonl(INADDR_ANY);

	rc = bind(listen_fd, (struct sockaddr *)&address, sizeof(address));
	DIE(rc < 0, "bind");

	rc = listen(listen_fd, BACKLOG);
	DIE(rc < 0, "listen");

	return listen_fd;
}

int main(int argc, char *argv[])
{
	enum { SERIAL, PROCESSES, THREADS, POOL } mode;
	pthread_t thread;
	char who[32];
	int listen_fd;
	pid_t pid;
	long i;
	int fd;
	int rc;

	if (argc == 2 && !strcmp(argv[1], "serial")) {
		mode = SERIAL;
	} else if (argc == 2 && !strcmp(argv[1], "processes")) {
		mode = PROCESSES;
	} else if (argc == 2 && !strcmp(argv[1], "threads")) {
		mode = THREADS;
	} else if (argc == 2 && !strcmp(argv[1], "pool")) {
		mode = POOL;
	} else {
		fprintf(stderr, "Usage: %s serial|processes|threads|pool\n",
			argv[0]);
		return 1;
	}

	setvbuf(stdout, NULL, _IOLBF, 0);

	/* A client that leaves early must not end the server with SIGPIPE. */
	signal(SIGPIPE, SIG_IGN);
	/* Children that end are not waited for; let the kernel drop them. */
	signal(SIGCHLD, SIG_IGN);

	listen_fd = create_listener();
	printf("[server] PID %d, mode \"%s\", listening on port %d\n", getpid(),
	       argv[1], PORT);

	if (mode == POOL) {
		for (i = 1; i <= POOL_SIZE; i++) {
			rc = pthread_create(&thread, NULL, pool_worker,
					    (void *)i);
			DIE(rc != 0, "pthread_create");
			pthread_detach(thread);
		}
		printf("[server] %d workers wait for connections\n", POOL_SIZE);
	}

	while (1) {
		fd = accept(listen_fd, NULL, NULL);
		DIE(fd < 0, "accept");

		switch (mode) {
		case SERIAL:
			/* Nobody calls accept() until this returns. */
			handle_connection(fd, "main");
			break;

		case PROCESSES:
			pid = fork();
			DIE(pid < 0, "fork");
			if (pid == 0) {
				close(listen_fd);
				snprintf(who, sizeof(who), "process %d",
					 getpid());
				handle_connection(fd, who);
				return 0;
			}
			/* The child has its own copy of the descriptor. */
			close(fd);
			break;

		case THREADS:
			rc = pthread_create(&thread, NULL, connection_thread,
					    (void *)(intptr_t)fd);
			DIE(rc != 0, "pthread_create");
			pthread_detach(thread);
			break;

		case POOL:
			queue_put(fd);
			break;
		}
	}

	return 0;
}
