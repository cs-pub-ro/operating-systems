// SPDX-License-Identifier: BSD-3-Clause

/*
 * A stream channel, built by hand: a ring buffer of eight bytes between two
 * threads.  One thread sends, the other receives.  Sending into a full buffer
 * sleeps, and so does receiving from an empty one, with the mutex and the
 * condition variables of lab 08.
 *
 * This is what the kernel keeps behind a pipe, only smaller.
 */

#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "utils.h"

#define CAPACITY	8

struct ring_buffer {
	char buffer[CAPACITY];
	size_t send_index;	/* where the next byte is put */
	size_t recv_index;	/* where the next byte is taken from */
	size_t filled;		/* how many bytes wait in the buffer */
	pthread_mutex_t lock;
	pthread_cond_t not_full;
	pthread_cond_t not_empty;
};

static struct ring_buffer rb = {
	.lock = PTHREAD_MUTEX_INITIALIZER,
	.not_full = PTHREAD_COND_INITIALIZER,
	.not_empty = PTHREAD_COND_INITIALIZER,
};

static const char message[] = "Hello, stream!";

/* Print the buffer, slot by slot.  The lock is held by the caller. */
static void show(const char *what, char c)
{
	size_t i;

	printf("%s '%c'   [", what, c);
	for (i = 0; i < CAPACITY; i++) {
		size_t offset = (i + CAPACITY - rb.recv_index) % CAPACITY;

		putchar(offset < rb.filled ? rb.buffer[i] : '.');
	}
	printf("]   filled: %zu\n", rb.filled);
}

static void rb_send(char c)
{
	pthread_mutex_lock(&rb.lock);
	while (rb.filled == CAPACITY) {
		printf("send       the buffer is full: sleep\n");
		pthread_cond_wait(&rb.not_full, &rb.lock);
	}
	rb.buffer[rb.send_index] = c;
	rb.send_index = (rb.send_index + 1) % CAPACITY;
	rb.filled++;
	show("send", c);
	pthread_cond_signal(&rb.not_empty);
	pthread_mutex_unlock(&rb.lock);
}

static char rb_recv(void)
{
	char c;

	pthread_mutex_lock(&rb.lock);
	while (rb.filled == 0) {
		printf("recv       the buffer is empty: sleep\n");
		pthread_cond_wait(&rb.not_empty, &rb.lock);
	}
	c = rb.buffer[rb.recv_index];
	rb.recv_index = (rb.recv_index + 1) % CAPACITY;
	rb.filled--;
	show("recv", c);
	pthread_cond_signal(&rb.not_full);
	pthread_mutex_unlock(&rb.lock);

	return c;
}

/* The sender is in a hurry: it sends the whole message, byte after byte. */
static void *sender(void *arg)
{
	size_t i;

	(void)arg;

	/* Let the receiver get there first, and find nothing. */
	usleep(100 * 1000);

	for (i = 0; i < strlen(message); i++)
		rb_send(message[i]);

	return NULL;
}

/* The receiver is slow: it takes a byte, and thinks about it. */
static void *receiver(void *arg)
{
	size_t i;

	(void)arg;

	for (i = 0; i < strlen(message); i++) {
		rb_recv();
		usleep(50 * 1000);
	}

	return NULL;
}

int main(void)
{
	pthread_t send_tid, recv_tid;
	int rc;

	setvbuf(stdout, NULL, _IOLBF, 0);
	printf("a ring buffer of %d bytes, and a message of %zu\n", CAPACITY,
	       strlen(message));

	rc = pthread_create(&recv_tid, NULL, receiver, NULL);
	DIE(rc != 0, "pthread_create");
	rc = pthread_create(&send_tid, NULL, sender, NULL);
	DIE(rc != 0, "pthread_create");

	pthread_join(send_tid, NULL);
	pthread_join(recv_tid, NULL);

	return 0;
}
