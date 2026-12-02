// SPDX-License-Identifier: BSD-3-Clause

/*
 * The database of sessions 03 and 07, to be kept in a file instead of in
 * memory: the file is the array of records, one after another, and what was
 * added by one run of the program is there for the next.  For now the
 * records are in a heap array, as in session 07, and are gone when the
 * program ends.  It is driven by files of commands, one thread per file:
 *
 *     add <id> <name>      store a record
 *     find <id>            look a record up
 *
 *     ./db <database-file> [commands-file]...
 *     ./db data.db commands-1.txt commands-2.txt commands-3.txt commands-4.txt
 *     ./db data.db
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>

#define CHUNK		4
#define NAME_LEN	32
#define LINE_LEN	128
#define MAX_THREADS	64

/* One record: 36 bytes, in memory, and in the file as well. */
struct record {
	int id;
	char name[NAME_LEN];
};

/*
 * TODO 1: the records move to a file.  Decide which of these fields are
 * still needed, and what the database has to hold on to instead.
 */
struct database {
	struct record *records;	/* heap array of `capacity` records        */
	size_t count;		/* records currently in use                */
	size_t capacity;	/* records the array can hold              */
	pthread_mutex_t lock;	/* protects the three above                */
};

/* What one thread works on: a file of commands, and its own tally. */
struct worker {
	const char *path;	/* the file of commands                    */
	struct database *db;	/* the database, shared by all the threads */
	size_t adds;		/* records this thread added               */
	size_t finds;		/* lookups this thread made                */
	size_t found;		/* lookups that found their record         */
	size_t errors;		/* lines that were not a command           */
};

/* Seconds since some fixed point in the past; only differences mean anything. */
static double now(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);

	return ts.tv_sec + ts.tv_nsec / 1e9;
}

/*
 * Open the file the database is kept in, creating it if it is not there,
 * and work out how many records it holds.  Returns 0 on success, -1 if the
 * file cannot be used.
 *
 * TODO 2: open the file, for reading and for writing, without losing what
 * is in it.  The records all have one size: the size of the file says how
 * many there are, and whether the file is a database at all.
 */
static int db_open(struct database *db, const char *path)
{
	printf("%s: not used yet, the records are kept in memory\n", path);

	db->records = NULL;
	db->count = 0;
	db->capacity = 0;
	pthread_mutex_init(&db->lock, NULL);

	return 0;
}

/*
 * Add one record, at the end.
 * Returns 0 on success, -1 if the record could not be stored.
 *
 * TODO 3: write the record to the file, after the last one, instead of
 * putting it in the array.  All of its bytes go to the file: look at which
 * of them the three lines below give a value to.  Then decide what the lock
 * protects now.
 */
static int db_add(struct database *db, int id, const char *name)
{
	struct record record;
	int rc = 0;

	/* Build the record first, in a local variable, outside the lock. */
	record.id = id;
	strncpy(record.name, name, NAME_LEN - 1);
	record.name[NAME_LEN - 1] = '\0';

	pthread_mutex_lock(&db->lock);

	if (db->count == db->capacity) {
		size_t new_capacity = db->capacity + CHUNK;
		struct record *tmp;

		tmp = realloc(db->records, new_capacity * sizeof(*tmp));
		if (tmp == NULL) {
			rc = -1;
			goto out;
		}

		db->records = tmp;
		db->capacity = new_capacity;
	}

	db->records[db->count] = record;
	db->count++;

out:
	/* One way out of the function, so that the lock is always released. */
	pthread_mutex_unlock(&db->lock);

	return rc;
}

/*
 * Look up the record with the given id.  If there is one, copy it into
 * `*out` and return 0; otherwise return -1.
 *
 * TODO 4: read the records from the file, from the first one on, instead
 * of walking the array.  In session 07 this function needed the lock
 * because of what db_add() did to the array; say why it needs it now.
 */
static int db_find(struct database *db, int id, struct record *out)
{
	int rc = -1;
	size_t i;

	pthread_mutex_lock(&db->lock);

	for (i = 0; i < db->count; i++) {
		if (db->records[i].id == id) {
			*out = db->records[i];
			rc = 0;
			break;
		}
	}

	pthread_mutex_unlock(&db->lock);

	return rc;
}

/*
 * Let go of the database.  Returns 0 on success, -1 on an error.
 *
 * TODO 5: there is a file to close.  Find out, in the lecture or in
 * `man 2 fsync`, what a write() that returned has and has not promised.
 */
static int db_close(struct database *db)
{
	free(db->records);
	pthread_mutex_destroy(&db->lock);

	return 0;
}

/*
 * What every thread runs: read the commands in its file, one per line, and
 * run each against the database.  Already written, and there is nothing to
 * change in it.
 */
static void *run_commands(void *arg)
{
	struct worker *w = arg;
	char line[LINE_LEN], name[NAME_LEN];
	struct record record;
	FILE *file;
	int id;

	file = fopen(w->path, "r");
	if (file == NULL) {
		perror(w->path);
		w->errors++;
		return NULL;
	}

	while (fgets(line, sizeof(line), file) != NULL) {
		if (sscanf(line, "add %d %31s", &id, name) == 2) {
			if (db_add(w->db, id, name) == 0)
				w->adds++;
			else
				w->errors++;
		} else if (sscanf(line, "find %d", &id) == 1) {
			w->finds++;
			if (db_find(w->db, id, &record) == 0)
				w->found++;
		} else {
			w->errors++;
		}
	}
	fclose(file);

	return NULL;
}

int main(int argc, char *argv[])
{
	struct worker workers[MAX_THREADS];
	pthread_t threads[MAX_THREADS];
	size_t adds, finds, found, errors, before;
	double t_start, t_end;
	struct database db;
	int nthreads, i, rc;

	if (argc < 2 || argc - 2 > MAX_THREADS) {
		fprintf(stderr, "Usage: %s <database-file> [commands-file]... (at most %d)\n",
			argv[0], MAX_THREADS);
		exit(EXIT_FAILURE);
	}
	nthreads = argc - 2;

	if (db_open(&db, argv[1]) < 0)
		exit(EXIT_FAILURE);
	before = db.count;

	t_start = now();

	/* One worker per file, each with its own tally, all on one database. */
	for (i = 0; i < nthreads; i++) {
		memset(&workers[i], 0, sizeof(workers[i]));
		workers[i].path = argv[i + 2];
		workers[i].db = &db;
	}

	for (i = 0; i < nthreads; i++) {
		rc = pthread_create(&threads[i], NULL, run_commands, &workers[i]);
		if (rc != 0) {
			fprintf(stderr, "pthread_create: %s\n", strerror(rc));
			exit(EXIT_FAILURE);
		}
	}

	/* The tallies are read only after the thread that wrote them is gone. */
	adds = 0;
	finds = 0;
	found = 0;
	errors = 0;
	for (i = 0; i < nthreads; i++) {
		pthread_join(threads[i], NULL);
		adds += workers[i].adds;
		finds += workers[i].finds;
		found += workers[i].found;
		errors += workers[i].errors;
	}

	t_end = now();

	printf("records: %zu at the start, %zu now\n", before, db.count);
	printf("adds:    %zu\n", adds);
	printf("finds:   %zu, found %zu\n", finds, found);
	printf("errors:  %zu\n", errors);
	printf("%d thread(s), %.3f s\n", nthreads, t_end - t_start);

	if (db_close(&db) < 0)
		return -1;

	return 0;
}
