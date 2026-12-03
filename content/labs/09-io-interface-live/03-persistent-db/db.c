// SPDX-License-Identifier: BSD-3-Clause

/*
 * The in-memory database of session 03, made to outlive the program.  The
 * records are kept in memory, in the growable array of session 03, and every
 * command works on them there.  The `commit` command writes all of them to a
 * file, and the next run of the program starts by loading that file.
 *
 *     ./db [file]                  (the file is db.bin if none is given)
 *
 * Commands, read from standard input:
 *     add <id> <name>     add a record
 *     del <id>            remove the record with that id
 *     print               print every record
 *     commit              write the database to the file
 *
 * What has not been committed when the input ends is lost.
 *
 * The file is binary, and every integer in it is 4 bytes, in the byte order
 * of the machine (little-endian on x86-64):
 *
 *     "SODB"              4 bytes: says what kind of file this is
 *     version             uint32_t, DB_VERSION
 *     count               uint32_t, the number of records
 *     count records, each:
 *         id              int32_t
 *         length          uint32_t, the length of the name, less than NAME_LEN
 *         name            `length` bytes, with no '\0' after them
 *
 * The length in front of every name is what makes the file unambiguous:
 * whatever bytes a name holds, the reader knows how many of them to take,
 * and where the next record starts.
 */

#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define CHUNK		4		/* the array grows and shrinks by this many */
#define NAME_LEN	32

#define DEFAULT_PATH	"db.bin"
#define DB_MAGIC	"SODB"
#define DB_MAGIC_LEN	4
#define DB_VERSION	1
#define PATH_LEN	4096

/* ------------------------------------------------------------------------
 * The database of session 03, unchanged: 03-memory-ops/bonus-in-mem-database.
 */

struct record {
	int id;
	char name[NAME_LEN];
};

struct database {
	struct record *records;
	size_t count;
	size_t capacity;
};

void db_init(struct database *db)
{
	db->records = NULL;
	db->count = 0;
	db->capacity = 0;
}

/* Add one record, growing by CHUNK when the array is full. */
int db_add(struct database *db, int id, const char *name)
{
	if (db->count == db->capacity) {
		size_t new_capacity = db->capacity + CHUNK;
		struct record *tmp;

		tmp = realloc(db->records, new_capacity * sizeof(*tmp));
		if (tmp == NULL)
			return -1;

		db->records = tmp;
		db->capacity = new_capacity;
	}

	db->records[db->count].id = id;
	strncpy(db->records[db->count].name, name, NAME_LEN - 1);
	db->records[db->count].name[NAME_LEN - 1] = '\0';
	db->count++;

	return 0;
}

/*
 * Remove the record with the given id, keeping the remaining records
 * contiguous, and shrink the array by CHUNK once a whole chunk is free.
 * Returns 0 if a record was removed, -1 if the id was not found.
 */
int db_remove(struct database *db, int id)
{
	size_t i;

	for (i = 0; i < db->count; i++)
		if (db->records[i].id == id)
			break;

	if (i == db->count)
		return -1;

	for (size_t j = i; j + 1 < db->count; j++)
		db->records[j] = db->records[j + 1];
	db->count--;

	if (db->capacity >= CHUNK && db->count <= db->capacity - CHUNK) {
		size_t new_capacity = db->capacity - CHUNK;

		if (new_capacity == 0) {
			free(db->records);
			db->records = NULL;
			db->capacity = 0;
		} else {
			struct record *tmp;

			tmp = realloc(db->records,
				      new_capacity * sizeof(*tmp));
			if (tmp != NULL) {
				db->records = tmp;
				db->capacity = new_capacity;
			}
		}
	}

	return 0;
}

void db_print(const struct database *db)
{
	printf("Database holds %zu record(s) (capacity %zu):\n",
	       db->count, db->capacity);

	for (size_t i = 0; i < db->count; i++)
		printf("  [%d] %s\n", db->records[i].id, db->records[i].name);
}

void db_free(struct database *db)
{
	free(db->records);
	db->records = NULL;
	db->count = 0;
	db->capacity = 0;
}

/* ------------------------------------------------------------------------
 * Reading and writing whole buffers, as in the demos of this session.
 */

/* Write all `count` bytes at `buf` to `fd`.  Returns 0, or -1. */
static int write_all(int fd, const void *buf, size_t count)
{
	const char *p = buf;
	ssize_t n;

	while (count > 0) {
		n = write(fd, p, count);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			return -1;
		}
		p += n;
		count -= n;
	}

	return 0;
}

/*
 * Read exactly `count` bytes from `fd` into `buf`.  Returns 0, or -1 if
 * there was an error or the input ended first.
 */
static int read_all(int fd, void *buf, size_t count)
{
	char *p = buf;
	ssize_t n;

	while (count > 0) {
		n = read(fd, p, count);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			return -1;
		}
		if (n == 0)
			return -1;	/* the file ended too soon */
		p += n;
		count -= n;
	}

	return 0;
}

/* ------------------------------------------------------------------------
 * The database on disk.
 */

/*
 * Load the records committed to the file at `path` into the empty database
 * `db`.  A file that does not exist is an empty database.  Returns the number
 * of records loaded, or -1 if the file cannot be read or is not a database
 * file in the format above, in which case `db` is left empty.
 */
static long db_load(struct database *db, const char *path)
{
	char magic[DB_MAGIC_LEN], name[NAME_LEN], extra;
	uint32_t version, count, len, i;
	int32_t id;
	ssize_t n;
	int fd;

	fd = open(path, O_RDONLY);
	if (fd < 0) {
		if (errno == ENOENT)
			return 0;	/* nothing committed yet */
		perror(path);
		return -1;
	}

	if (read_all(fd, magic, sizeof(magic)) < 0 || memcmp(magic, DB_MAGIC, DB_MAGIC_LEN) != 0)
		goto bad;
	if (read_all(fd, &version, sizeof(version)) < 0 || version != DB_VERSION)
		goto bad;
	if (read_all(fd, &count, sizeof(count)) < 0)
		goto bad;

	for (i = 0; i < count; i++) {
		if (read_all(fd, &id, sizeof(id)) < 0)
			goto bad;
		if (read_all(fd, &len, sizeof(len)) < 0 || len >= NAME_LEN)
			goto bad;
		if (read_all(fd, name, len) < 0)
			goto bad;
		name[len] = '\0';
		if (db_add(db, id, name) < 0) {
			fprintf(stderr, "out of memory\n");
			goto fail;
		}
	}

	/* The last record is the end of the file: nothing may follow it. */
	n = read(fd, &extra, 1);
	if (n != 0)
		goto bad;

	close(fd);

	return count;

bad:
	fprintf(stderr, "%s: not a database file, or a damaged one\n", path);
fail:
	close(fd);
	db_free(db);

	return -1;
}

/*
 * Write the whole database `db` to `fd`, in the format described at the top
 * of the file: the header, then every record.  Returns 0, or -1 on error.
 */
static int db_write(const struct database *db, int fd)
{
	/*
	 * TODO 1: write the header, then the records, with write_all(), in
	 * the order and with the sizes of the format at the top of the file.
	 * db_load() is the reader of the same format, and the reference for
	 * what it has to look like.
	 *
	 * Write every integer from a variable of the type the format gives
	 * it, uint32_t or int32_t, so that it takes exactly 4 bytes: the
	 * fields of the database are a size_t and an int, and a size_t is 8.
	 * A name is written as its length, then as many bytes as that,
	 * without the '\0' and without the rest of the NAME_LEN-byte array.
	 * Return -1 as soon as a write fails.
	 */

	(void)db;
	(void)fd;

	return 0;
}

/*
 * Commit the database `db` to the file at `path`, so that a later db_load()
 * of `path` gets the same records back.  A commit that fails half-way, or a
 * machine that stops in the middle of one, must leave `path` holding the
 * previous commit, whole.  Returns 0, or -1 on error, with nothing changed.
 */
static int db_commit(const struct database *db, const char *path)
{
	char tmp_path[PATH_LEN];

	if (snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path) >= (int)sizeof(tmp_path)) {
		fprintf(stderr, "%s: name too long\n", path);
		return -1;
	}

	/*
	 * TODO 2: never write into `path` itself: a commit that stopped in
	 * the middle would leave neither the old database nor the new one.
	 * Instead:
	 *
	 *   1. create `tmp_path` for writing, empty, readable by everyone
	 *      and writable by you (mode 0644);
	 *   2. write the database into it with db_write();
	 *   3. fsync() it: write() returns once the bytes are in the page
	 *      cache, in memory, and fsync() only once they are on the disk;
	 *   4. close it, and check that too;
	 *   5. rename() it over `path`, which replaces one file with the
	 *      other in a single step.
	 *
	 * If any step fails, say why with perror(), close the descriptor if
	 * it is still open, remove `tmp_path` with unlink(), and return -1.
	 */

	(void)db;

	return -1;
}

int main(int argc, char *argv[])
{
	const char *path = argc > 1 ? argv[1] : DEFAULT_PATH;
	struct database db;
	char cmd[16];
	char name[NAME_LEN];
	long loaded;
	int id;

	if (argc > 2) {
		fprintf(stderr, "Usage: %s [file]\n", argv[0]);
		return 1;
	}

	db_init(&db);

	loaded = db_load(&db, path);
	if (loaded < 0)
		return 1;
	fprintf(stderr, "%s: %ld record(s) loaded\n", path, loaded);

	while (scanf("%15s", cmd) == 1) {
		if (strcmp(cmd, "add") == 0) {
			if (scanf("%d %31s", &id, name) != 2)
				break;
			if (db_add(&db, id, name) != 0) {
				fprintf(stderr, "out of memory\n");
				goto fail;
			}
		} else if (strcmp(cmd, "del") == 0) {
			if (scanf("%d", &id) != 1)
				break;
			if (db_remove(&db, id) < 0)
				fprintf(stderr, "del: no record with id %d\n", id);
		} else if (strcmp(cmd, "print") == 0) {
			db_print(&db);
		} else if (strcmp(cmd, "commit") == 0) {
			if (db_commit(&db, path) == 0)
				fprintf(stderr, "%s: %zu record(s) committed\n", path, db.count);
			else
				fprintf(stderr, "%s: commit failed, the file holds the previous commit\n", path);
		} else {
			fprintf(stderr, "unknown command: %s\n", cmd);
		}
	}

	db_free(&db);

	return 0;

fail:
	db_free(&db);

	return 1;
}
