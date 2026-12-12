#include <stdint.h>

#include "include/utils.h"

uint32_t collatz_cpu_work(uint32_t seed)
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
