// SPDX-License-Identifier: BSD-3-Clause

/*
 * The database of sessions 03 and 07, kept in a file instead of in memory:
 * the file is the array of records, one after another, and what was added
 * by one run of the program is there for the next.  It is driven by files
 * of commands, one thread per file, as in session 07:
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

#define NAME_LEN	32
#define LINE_LEN	128
#define MAX_THREADS	64

/* One record, in memory and in the file alike: 36 bytes. */
struct record {
	int id;
	char name[NAME_LEN];
};

struct database {
	int fd;			/* the file the records are in             */
	size_t count;		/* how many records the file holds         */
	pthread_mutex_t lock;	/* protects the two above                  */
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
 */
static int db_open(struct database *db, const char *path)
{
	off_t size;

	/*
	 * Read and write, and no O_TRUNC: what is in the file is the
	 * database.  The permissions matter only if the file is created.
	 */
	db->fd = open(path, O_RDWR | O_CREAT, 0644);
	if (db->fd < 0) {
		perror(path);
		return -1;
	}

	/* The records all have one size, so the size of the file counts them. */
	size = lseek(db->fd, 0, SEEK_END);
	if (size < 0) {
		perror("lseek");
		close(db->fd);
		return -1;
	}
	if (size % sizeof(struct record) != 0) {
		fprintf(stderr, "%s: %lld bytes is not a whole number of records\n",
			path, (long long) size);
		close(db->fd);
		return -1;
	}

	db->count = size / sizeof(struct record);
	pthread_mutex_init(&db->lock, NULL);

	return 0;
}

/*
 * Add one record, at the end of the file.
 * Returns 0 on success, -1 if the record could not be written.
 */
static int db_add(struct database *db, int id, const char *name)
{
	struct record record;
	int rc = -1;

	/*
	 * Build the record first, in a local variable, outside the lock.
	 * All 36 bytes go to the file, so all 36 are given a value: what
	 * memset() does not clear would be whatever the stack held.
	 */
	memset(&record, 0, sizeof(record));
	record.id = id;
	strncpy(record.name, name, NAME_LEN - 1);

	/*
	 * The critical section: the file pointer belongs to the open file,
	 * not to the thread, so moving it and writing where it points must
	 * not be interleaved with another thread's lseek(), read() or write().
	 */
	pthread_mutex_lock(&db->lock);

	if (lseek(db->fd, db->count * sizeof(record), SEEK_SET) < 0)
		goto out;
	if (write(db->fd, &record, sizeof(record)) != sizeof(record))
		goto out;

	db->count++;
	rc = 0;

out:
	/* One way out of the function, so that the lock is always released. */
	pthread_mutex_unlock(&db->lock);

	return rc;
}

/*
 * Look up the record with the given id.  If there is one, copy it into
 * `*out` and return 0; otherwise return -1.
 */
static int db_find(struct database *db, int id, struct record *out)
{
	struct record record;
	int rc = -1;
	size_t i;

	/*
	 * A function that only reads the file still writes something shared:
	 * every read() moves the file pointer.
	 */
	pthread_mutex_lock(&db->lock);

	/* To the first record once; each read() then leaves it at the next. */
	if (lseek(db->fd, 0, SEEK_SET) < 0)
		goto out;

	for (i = 0; i < db->count; i++) {
		if (read(db->fd, &record, sizeof(record)) != sizeof(record))
			goto out;
		if (record.id == id) {
			*out = record;
			rc = 0;
			break;
		}
	}

out:
	pthread_mutex_unlock(&db->lock);

	return rc;
}

/*
 * Close the file.  Returns 0 on success, -1 if the records could not be
 * made to reach the disk.
 */
static int db_close(struct database *db)
{
	int rc = 0;

	/*
	 * write() returned when the kernel had the data in memory.  fsync()
	 * returns when the disk has it, and is where a late error shows.
	 */
	if (fsync(db->fd) < 0) {
		perror("fsync");
		rc = -1;
	}
	if (close(db->fd) < 0) {
		perror("close");
		rc = -1;
	}
	pthread_mutex_destroy(&db->lock);

	return rc;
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
