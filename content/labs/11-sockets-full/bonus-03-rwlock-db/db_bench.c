// SPDX-License-Identifier: BSD-3-Clause

/*
 * Load for the database server.
 *
 *     ./db_bench fill <file> <count>
 *         Write a database file of `count` records, ids 0 to count - 1,
 *         for the server to load when it starts.
 *
 *     ./db_bench run <port> <readers> <seconds> <count> [put | commit]
 *         Connect `readers` clients, each of which sends GET for random
 *         ids below `count`, one after another, for `seconds` seconds.
 *         With `put`, one more client sends a PUT every 10 ms; with
 *         `commit`, a COMMIT every 500 ms.  Then print how many requests
 *         were answered, and the longest wait.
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

#include "db.h"

#define MAX_READERS	64
#define LINE_LEN	128
#define PUT_PERIOD	0.010
#define COMMIT_PERIOD	0.500

struct client {
	int port;
	double deadline;	/* when to stop                            */
	unsigned int seed;	/* for the random ids of this client       */
	long count;		/* ids are below this                      */
	int writes;		/* 0: GET; 1: PUT; 2: COMMIT               */
	long requests;		/* answered                                */
	double total;		/* time spent waiting for the answers      */
	double longest;		/* the longest of those waits              */
	int failed;
};

static double now(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);

	return ts.tv_sec + ts.tv_nsec / 1e9;
}

static void pause_for(double seconds)
{
	struct timespec ts;

	ts.tv_sec = (time_t)seconds;
	ts.tv_nsec = (long)((seconds - ts.tv_sec) * 1e9);
	while (nanosleep(&ts, &ts) < 0 && errno == EINTR)
		;
}

/* A small random number generator of its own, one state per thread. */
static unsigned int next_random(unsigned int *state)
{
	*state ^= *state << 13;
	*state ^= *state >> 17;
	*state ^= *state << 5;

	return *state;
}

static int connect_local(int port)
{
	struct sockaddr_in addr;
	int fd;

	fd = socket(AF_INET, SOCK_STREAM, 0);
	if (fd < 0) {
		perror("socket");
		return -1;
	}

	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	addr.sin_port = htons(port);

	if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
		perror("connect");
		close(fd);
		return -1;
	}

	return fd;
}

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

static void *run_client(void *arg)
{
	struct client *c = arg;
	char line[LINE_LEN];
	double start, waited, next = now();
	FILE *in;
	int fd, len;

	fd = connect_local(c->port);
	if (fd < 0) {
		c->failed = 1;
		return NULL;
	}
	in = fdopen(fd, "r");
	if (in == NULL) {
		perror("fdopen");
		close(fd);
		c->failed = 1;
		return NULL;
	}

	while (now() < c->deadline) {
		if (c->writes == 0)
			len = snprintf(line, sizeof(line), "GET %ld\n",
				       (long)(next_random(&c->seed) % c->count));
		else if (c->writes == 1)
			len = snprintf(line, sizeof(line), "PUT %ld changed\n",
				       (long)(next_random(&c->seed) % c->count));
		else
			len = snprintf(line, sizeof(line), "COMMIT\n");

		start = now();
		if (send_all(fd, line, len) < 0 ||
		    fgets(line, sizeof(line), in) == NULL) {
			fprintf(stderr, "the server closed the connection\n");
			c->failed = 1;
			break;
		}
		waited = now() - start;

		if (strncmp(line, "OK", 2) != 0) {
			fprintf(stderr, "unexpected reply: %s", line);
			c->failed = 1;
			break;
		}

		c->requests++;
		c->total += waited;
		if (waited > c->longest)
			c->longest = waited;

		if (c->writes) {
			next += c->writes == 1 ? PUT_PERIOD : COMMIT_PERIOD;
			if (next > now())
				pause_for(next - now());
		}
	}

	fclose(in);

	return NULL;
}

static int fill(const char *path, long count)
{
	struct record record;
	FILE *file;
	long id;

	file = fopen(path, "w");
	if (file == NULL) {
		perror(path);
		return -1;
	}

	for (id = 0; id < count; id++) {
		memset(&record, 0, sizeof(record));
		record.id = id;
		snprintf(record.name, sizeof(record.name), "name%ld", id);
		if (fwrite(&record, sizeof(record), 1, file) != 1) {
			perror(path);
			fclose(file);
			return -1;
		}
	}

	if (fclose(file) != 0) {
		perror(path);
		return -1;
	}
	printf("%s: %ld records\n", path, count);

	return 0;
}

static void usage(const char *name)
{
	fprintf(stderr,
		"Usage: %s fill <file> <count>\n"
		"       %s run <port> <readers> <seconds> <count> [put | commit]\n",
		name, name);
	exit(EXIT_FAILURE);
}

int main(int argc, char *argv[])
{
	static struct client clients[MAX_READERS + 1];
	pthread_t threads[MAX_READERS + 1];
	long gets = 0, count;
	double seconds, longest = 0, deadline;
	int readers, total, i, rc, failed = 0;

	if (argc == 4 && strcmp(argv[1], "fill") == 0) {
		count = atol(argv[3]);
		if (count < 1)
			usage(argv[0]);
		return fill(argv[2], count) == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
	}

	if ((argc != 6 && argc != 7) || strcmp(argv[1], "run") != 0)
		usage(argv[0]);

	readers = atoi(argv[3]);
	seconds = atof(argv[4]);
	count = atol(argv[5]);
	if (readers < 1 || readers > MAX_READERS || seconds <= 0 || count < 1)
		usage(argv[0]);

	total = readers;
	deadline = now() + seconds;
	for (i = 0; i < readers + 1; i++) {
		clients[i].port = atoi(argv[2]);
		clients[i].deadline = deadline;
		clients[i].seed = 2463534242u + i * 7919;
		clients[i].count = count;
	}
	if (argc == 7) {
		if (strcmp(argv[6], "put") == 0)
			clients[readers].writes = 1;
		else if (strcmp(argv[6], "commit") == 0)
			clients[readers].writes = 2;
		else
			usage(argv[0]);
		total++;
	}

	for (i = 0; i < total; i++) {
		rc = pthread_create(&threads[i], NULL, run_client, &clients[i]);
		if (rc != 0) {
			fprintf(stderr, "pthread_create: %s\n", strerror(rc));
			exit(EXIT_FAILURE);
		}
	}
	for (i = 0; i < total; i++)
		pthread_join(threads[i], NULL);

	for (i = 0; i < readers; i++) {
		gets += clients[i].requests;
		if (clients[i].longest > longest)
			longest = clients[i].longest;
		failed |= clients[i].failed;
	}

	printf("%d readers, %.1f s: %ld GET, %.0f per second, longest wait %.1f ms\n",
	       readers, seconds, gets, gets / seconds, longest * 1e3);

	if (total > readers) {
		struct client *w = &clients[readers];

		printf("%s: %ld answered, average wait %.1f ms, longest %.1f ms\n",
		       w->writes == 1 ? "PUT" : "COMMIT", w->requests,
		       w->requests ? w->total / w->requests * 1e3 : 0,
		       w->longest * 1e3);
		failed |= w->failed;
	}

	return failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
