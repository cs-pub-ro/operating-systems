/* SPDX-License-Identifier: BSD-3-Clause */

/*
 * The in-memory database of sessions 07 and 09, behind a read-write lock:
 * records of an id and a name, kept in a heap array that grows as needed.
 * Any number of threads can read it at the same time; a thread that changes
 * it has it to itself.  COMMIT
 * writes the array to a file, in the format of session 09: the records one
 * after another, 36 bytes each.
 */

#ifndef DB_H
#define DB_H

#include <pthread.h>
#include <stddef.h>

#define NAME_LEN	32

struct record {
	int id;
	char name[NAME_LEN];
};

struct database {
	struct record *records;	/* heap array of `capacity` records        */
	size_t count;		/* records currently in use                */
	size_t capacity;	/* records the array can hold              */
	pthread_rwlock_t lock;	/* protects the three fields above         */
};

/* An empty database.  Returns 0, or -1. */
int db_init(struct database *db);

/* Release the memory of the database. */
void db_free(struct database *db);

/*
 * Copy the name of record `id` into `name`.
 * Returns 0, or -1 if there is no such record.
 */
int db_get(struct database *db, int id, char name[NAME_LEN]);

/*
 * Give record `id` the name `name`, adding the record if there is none.
 * Returns 0, or -1 if there is no memory for it.
 */
int db_put(struct database *db, int id, const char *name);

/* Remove record `id`.  Returns 0, or -1 if there is no such record. */
int db_delete(struct database *db, int id);

/*
 * Write every record to the file `path`, replacing what it held.
 * Returns the number of records written, or -1, with errno set.
 */
long db_commit(struct database *db, const char *path);

/*
 * Add the records of the file `path` to the database.  A file that does not
 * exist holds no records.
 * Returns the number of records read, or -1.
 */
long db_load(struct database *db, const char *path);

#endif
