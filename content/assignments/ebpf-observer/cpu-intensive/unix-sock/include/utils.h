#ifndef __UNIX_SOCK_UTILS_H_
#define __UNIX_SOCK_UTILS_H_

#include <stdint.h>
#include <stddef.h>
#include <sys/socket.h>
#include <errno.h>
#include <sys/uio.h>

#define SOCKET_PATH "/tmp/producer_consumer.sock"
#define MAX_VALUES_PRODUCED 10000
#define COLLATZ_BATCH 3000
#define IOV_BATCH_LIMIT 1024

static inline uint32_t collatz_cpu_work(uint32_t seed)
{
	uint32_t total_steps = 0;

	for (uint32_t offset = 1; offset <= COLLATZ_BATCH; ++offset) {
		uint64_t n = (uint64_t)seed + offset + 100000;

		while (n > 1) {
			if (n % 2 == 0)
				n /= 2;
			else
				n = 3 * n + 1;
			total_steps++;
		}
	}

	return total_steps;
}

static inline int send_all_iov(int fd, struct iovec *iov, size_t iov_cnt)
{
	size_t idx = 0;

	while (idx < iov_cnt) {
		size_t batch = iov_cnt - idx;

		if (batch > IOV_BATCH_LIMIT)
			batch = IOV_BATCH_LIMIT;

		ssize_t n = writev(fd, &iov[idx], (int)batch);

		if (n < 0 && errno == EINTR)
			continue;
		if (n <= 0)
			return -1;

		size_t bytes = (size_t)n;

		while (idx < iov_cnt && bytes >= iov[idx].iov_len) {
			bytes -= iov[idx].iov_len;
			idx++;
		}
		if (idx < iov_cnt && bytes > 0) {
			iov[idx].iov_base = (char *)iov[idx].iov_base + bytes;
			iov[idx].iov_len -= bytes;
		}
	}

	return 0;
}

static inline int recv_all_iov(int fd, struct iovec *iov, size_t iov_cnt)
{
	size_t idx = 0;

	while (idx < iov_cnt) {
		size_t batch = iov_cnt - idx;

		if (batch > IOV_BATCH_LIMIT)
			batch = IOV_BATCH_LIMIT;

		ssize_t n = readv(fd, &iov[idx], (int)batch);

		if (n < 0 && errno == EINTR)
			continue;
		if (n < 0)
			return -1;
		if (n == 0)
			return idx == 0 ? 0 : -1;

		size_t bytes = (size_t)n;

		while (idx < iov_cnt && bytes >= iov[idx].iov_len) {
			bytes -= iov[idx].iov_len;
			idx++;
		}
		if (idx < iov_cnt && bytes > 0) {
			iov[idx].iov_base = (char *)iov[idx].iov_base + bytes;
			iov[idx].iov_len -= bytes;
		}
	}

	return 1;
}
#endif // __UNIX_SOCK_UTILS_H_
