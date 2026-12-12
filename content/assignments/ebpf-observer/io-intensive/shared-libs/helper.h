#ifndef MARKET_DATA_HASHMAP_H
#define MARKET_DATA_HASHMAP_H

#include <errno.h>
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct element {
	char *key;
	unsigned int value;
	struct element *next;
} Element;

typedef struct hmap {
	Element **element;
	size_t size;
	size_t capacity;
	pthread_mutex_t mutex;
} HashMap;

/* A map belongs to one process. Concurrent map_set/map_get calls are serialized by
 * mutex; direct field/list access must also hold mutex while workers run.
 * Initialize before starting workers, destroy after they finish, and never
 * copy an initialized HashMap (its mutex cannot be copied).
 */

/* FNV-1a hashes every byte of a null-terminated symbol. */
static inline uint64_t hash_symbol(const char *symbol)
{
	uint64_t hash = UINT64_C(14695981039346656037);

	for (const unsigned char *p = (const unsigned char *)symbol; *p; ++p) {
		hash ^= *p;
		hash *= UINT64_C(1099511628211);
	}

	return hash;
}

/* Initialize a fresh map; destroy an existing map before reinitializing it.
 * Returns 0 on success or -1 on failure.
 */
static inline int map_init(HashMap *map, size_t capacity)
{
	if (map == NULL || capacity == 0) {
		errno = EINVAL;
		return -1;
	}

	Element **buckets = (Element **) calloc(capacity, sizeof(*buckets));

	if (buckets == NULL)
		return -1;

	int error = pthread_mutex_init(&map->mutex, NULL);

	if (error != 0) {
		free(buckets);
		errno = error;
		return -1;
	}

	map->element = buckets;
	map->size = 0;
	map->capacity = capacity;
	return 0;
}

/* Returns 1 for a new symbol, 0 for an update, or -1 on failure.
 * The map owns a copy of the symbol, so callers may reuse their input buffer.
 */
static inline int map_set(HashMap *map, const char *symbol, unsigned int price)
{
	if (map == NULL || map->element == NULL || map->capacity == 0 ||
		symbol == NULL || symbol[0] == '\0') {
		errno = EINVAL;
		return -1;
	}

	int error = pthread_mutex_lock(&map->mutex);

	if (error != 0) {
		errno = error;
		return -1;
	}

	size_t bucket = hash_symbol(symbol) % map->capacity;

	for (Element *entry = map->element[bucket]; entry != NULL;
		 entry = entry->next) {
		if (strcmp(entry->key, symbol) == 0) {
			entry->value = price;
			pthread_mutex_unlock(&map->mutex);
			return 0;
		}
	}

	Element *entry = (Element *) malloc(sizeof(*entry));

	if (entry == NULL) {
		int saved_errno = errno;

		pthread_mutex_unlock(&map->mutex);
		errno = saved_errno;
		return -1;
	}

	size_t length = strlen(symbol) + 1;

	entry->key = (char *) malloc(length);
	if (entry->key == NULL) {
		int saved_errno = errno;

		free(entry);
		pthread_mutex_unlock(&map->mutex);
		errno = saved_errno;
		return -1;
	}

	memcpy(entry->key, symbol, length);
	entry->value = price;
	entry->next = map->element[bucket];
	map->element[bucket] = entry;
	++map->size;
	pthread_mutex_unlock(&map->mutex);
	return 1;
}

/* Returns a stock's symbol and a snapshot of its latest price.
 * The returned key belongs to the map: do not modify/free it, and use it only
 * until map_destroy. The returned next pointer is always NULL.
 * A NULL key indicates a missing symbol (errno = ENOENT) or an error.
 */
static inline Element map_get(HashMap *map, const char *symbol)
{
	Element result = {0};

	if (map == NULL || map->element == NULL || map->capacity == 0 ||
		symbol == NULL || symbol[0] == '\0') {
		errno = EINVAL;
		return result;
	}

	int error = pthread_mutex_lock(&map->mutex);

	if (error != 0) {
		errno = error;
		return result;
	}

	size_t bucket = hash_symbol(symbol) % map->capacity;

	for (Element *entry = map->element[bucket]; entry != NULL;
		 entry = entry->next) {
		if (strcmp(entry->key, symbol) == 0) {
			result.key = entry->key;
			result.value = entry->value;
			break;
		}
	}

	pthread_mutex_unlock(&map->mutex);
	if (result.key == NULL)
		errno = ENOENT;
	return result;
}

/* No other thread may be using the map during destruction.
 * Also accepts NULL or a zero-initialized/already destroyed map.
 */
static inline void map_destroy(HashMap *map)
{
	if (map == NULL)
		return;

	if (map->element != NULL) {
		for (size_t bucket = 0; bucket < map->capacity; ++bucket) {
			Element *entry = map->element[bucket];

			while (entry != NULL) {
				Element *next = entry->next;

				free(entry->key);
				free(entry);
				entry = next;
			}
		}
		pthread_mutex_destroy(&map->mutex);
	}

	free(map->element);
	map->element = NULL;
	map->size = 0;
	map->capacity = 0;
}

#endif /* MARKET_DATA_HASHMAP_H */
