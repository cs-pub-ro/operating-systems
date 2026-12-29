// SPDX-License-Identifier: BSD-3-Clause

/*
 * The database: an array of records behind one mutex, and the two
 * functions that move it to a file and back.
 */

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

#include "db.h"

#define CHUNK		64
#define PATH_LEN	4096

int db_init(struct database *db)
{
	db->records = NULL;
	db->count = 0;
	db->capacity = 0;

	return pthread_mutex_init(&db->lock, NULL) == 0 ? 0 : -1;
}

void db_free(struct database *db)
{
	free(db->records);
	db->records = NULL;
	db->count = 0;
	db->capacity = 0;
	pthread_mutex_destroy(&db->lock);
}

/* The index of record `id`, or -1.  The caller holds the lock. */
static long find(struct database *db, int id)
{
	size_t i;

	for (i = 0; i < db->count; i++) {
		if (db->records[i].id == id)
			return i;
	}

	return -1;
}

/*
 * Add a record at the end, growing the array by CHUNK when it is full.
 * The caller holds the lock.  Returns 0, or -1.
 */
static int append(struct database *db, int id, const char *name)
{
	struct record *tmp;

	if (db->count == db->capacity) {
		tmp = realloc(db->records,
			      (db->capacity + CHUNK) * sizeof(*tmp));
		if (tmp == NULL)
			return -1;
		db->records = tmp;
		db->capacity += CHUNK;
	}

	db->records[db->count].id = id;
	/* strncpy() fills the rest with '\0': no stray bytes go to the file. */
	strncpy(db->records[db->count].name, name, NAME_LEN - 1);
	db->records[db->count].name[NAME_LEN - 1] = '\0';
	db->count++;

	return 0;
}

/*
 * TODO 1: several threads call these three functions at the same time, on
 * the same array.  Lock `db->lock` before find() and unlock it before each
 * return, in db_get(), db_put() and db_delete().  Without the lock, a
 * thread can search the array while another one moves it to a larger
 * block with realloc(), or adds a record over the one just added.
 */
int db_get(struct database *db, int id, char name[NAME_LEN])
{
	long i;
	int rc = -1;

	i = find(db, id);
	if (i >= 0) {
		/* A copy: the array can move as soon as the lock is released. */
		memcpy(name, db->records[i].name, NAME_LEN);
		rc = 0;
	}

	return rc;
}

int db_put(struct database *db, int id, const char *name)
{
	long i;
	int rc = 0;

	/* The search and the change are one critical section. */
	i = find(db, id);
	if (i >= 0) {
		strncpy(db->records[i].name, name, NAME_LEN - 1);
		db->records[i].name[NAME_LEN - 1] = '\0';
	} else {
		rc = append(db, id, name);
	}

	return rc;
}

int db_delete(struct database *db, int id)
{
	long i;
	int rc = -1;

	i = find(db, id);
	if (i >= 0) {
		/* The last record takes the place of the one removed. */
		db->records[i] = db->records[db->count - 1];
		db->count--;
		rc = 0;
	}

	return rc;
}

/*
 * Write all `len` bytes at `buf` to `fd`: write() may write fewer bytes than
 * asked, and a signal may interrupt it.  Returns 0, or -1.
 */
static int write_all(int fd, const void *buf, size_t len)
{
	const char *p = buf;
	ssize_t n;

	while (len > 0) {
		n = write(fd, p, len);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			return -1;
		}
		p += n;
		len -= n;
	}

	return 0;
}

long db_commit(struct database *db, const char *path)
{
	char tmp[PATH_LEN];
	long count = -1;
	int fd;

	if (snprintf(tmp, sizeof(tmp), "%s.tmp", path) >= (int)sizeof(tmp)) {
		errno = ENAMETOOLONG;
		return -1;
	}

	/*
	 * TODO 2: this version writes over the old file.  open() with
	 * O_TRUNC empties it first, so a crash, a full disk or an error in
	 * the middle leaves half a database, or none.  Change it:
	 *   - hold `db->lock` for the whole commit, so that the file gets the
	 *     records as they are at one moment;
	 *   - write the records to `tmp`, a new file next to the old one;
	 *   - fsync() it, so that the data is on the disk;
	 *   - close() it, and rename() it to `path`.  rename() replaces the
	 *     old file in one step;
	 *   - on any error, close and unlink() `tmp`, and return -1 with the
	 *     errno of the error: save errno before the calls that clean up.
	 */
	fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (fd < 0)
		return -1;

	if (write_all(fd, db->records, db->count * sizeof(struct record)) == 0)
		count = db->count;

	close(fd);

	return count;
}

long db_load(struct database *db, const char *path)
{
	struct record record;
	long count = 0;
	FILE *file;

	file = fopen(path, "r");
	if (file == NULL) {
		if (errno == ENOENT)
			return 0;
		perror(path);
		return -1;
	}

	pthread_mutex_lock(&db->lock);

	/* fread() reads a whole record, in as many read() calls as it takes. */
	while (fread(&record, sizeof(record), 1, file) == 1) {
		record.name[NAME_LEN - 1] = '\0';
		/* The ids in the file are unique: no need to look them up. */
		if (append(db, record.id, record.name) < 0) {
			fprintf(stderr, "%s: out of memory\n", path);
			count = -1;
			goto out;
		}
		count++;
	}

	if (ferror(file)) {
		perror(path);
		count = -1;
	} else if (ftell(file) % sizeof(record) != 0) {
		fprintf(stderr, "%s: the last record is incomplete\n", path);
		count = -1;
	}

out:
	pthread_mutex_unlock(&db->lock);
	fclose(file);

	return count;
}
