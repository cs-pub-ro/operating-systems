// SPDX-License-Identifier: BSD-3-Clause

/*
 * The database: an array of records behind a read-write lock, and the two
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

	return pthread_rwlock_init(&db->lock, NULL) == 0 ? 0 : -1;
}

void db_free(struct database *db)
{
	free(db->records);
	db->records = NULL;
	db->count = 0;
	db->capacity = 0;
	pthread_rwlock_destroy(&db->lock);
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

int db_get(struct database *db, int id, char name[NAME_LEN])
{
	long i;
	int rc = -1;

	/* Only reads: other readers can be in at the same time. */
	pthread_rwlock_rdlock(&db->lock);

	i = find(db, id);
	if (i >= 0) {
		/* A copy: the array can move as soon as the lock is released. */
		memcpy(name, db->records[i].name, NAME_LEN);
		rc = 0;
	}

	pthread_rwlock_unlock(&db->lock);

	return rc;
}

int db_put(struct database *db, int id, const char *name)
{
	long i;
	int rc = 0;

	pthread_rwlock_wrlock(&db->lock);

	/* The search and the change are one critical section. */
	i = find(db, id);
	if (i >= 0) {
		strncpy(db->records[i].name, name, NAME_LEN - 1);
		db->records[i].name[NAME_LEN - 1] = '\0';
	} else {
		rc = append(db, id, name);
	}

	pthread_rwlock_unlock(&db->lock);

	return rc;
}

int db_delete(struct database *db, int id)
{
	long i;
	int rc = -1;

	pthread_rwlock_wrlock(&db->lock);

	i = find(db, id);
	if (i >= 0) {
		/* The last record takes the place of the one removed. */
		db->records[i] = db->records[db->count - 1];
		db->count--;
		rc = 0;
	}

	pthread_rwlock_unlock(&db->lock);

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
	int fd, error;

	if (snprintf(tmp, sizeof(tmp), "%s.tmp", path) >= (int)sizeof(tmp)) {
		errno = ENAMETOOLONG;
		return -1;
	}

	/*
	 * The write lock, for the whole commit: the file gets the records as
	 * they are at one moment, and two commits do not write the temporary
	 * file at the same time.  COMMIT only reads the records, but a read
	 * lock would let two commits in together.
	 */
	pthread_rwlock_wrlock(&db->lock);

	/*
	 * Write a new file next to the old one, then put it in its place.
	 * Until rename(), the old file is complete and unchanged; a crash
	 * in the middle leaves a temporary file, never half a database.
	 */
	fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (fd < 0)
		goto out;

	if (write_all(fd, db->records, db->count * sizeof(struct record)) < 0)
		goto fail;

	/* Ask the kernel to put the data on the disk before going on. */
	if (fsync(fd) < 0)
		goto fail;

	if (close(fd) < 0) {
		fd = -1;
		goto fail;
	}
	fd = -1;

	/* rename() replaces `path` in one step: readers see old or new. */
	if (rename(tmp, path) < 0)
		goto fail;

	count = db->count;
	goto out;

fail:
	error = errno;
	if (fd >= 0)
		close(fd);
	unlink(tmp);
	errno = error;
out:
	pthread_rwlock_unlock(&db->lock);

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

	pthread_rwlock_wrlock(&db->lock);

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
	pthread_rwlock_unlock(&db->lock);
	fclose(file);

	return count;
}
