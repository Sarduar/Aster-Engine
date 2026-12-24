#ifndef ASTER_BENCH_PROFILE_H
#define ASTER_BENCH_PROFILE_H
#ifdef ASTER_BENCH_PROFILE
#include <time.h>
#include <stdint.h>
typedef struct {
	clock_t particle_project, particle_sort, raster_circle, raster_glow;
	clock_t bloom_extract, bloom_blur, bloom_resolve;
	uint64_t particle_calls, circle_calls, glow_calls, bloom_calls;
} AsterBenchProfile;
extern AsterBenchProfile aster_bench_profile;
#define ASTER_BENCH_START(name) clock_t name = clock()
#define ASTER_BENCH_ADD(field, start)                                          \
	do {                                                                   \
		aster_bench_profile.field += clock() - (start);                \
	} while (0)
#define ASTER_BENCH_COUNT(field) (++aster_bench_profile.field)
#else
#define ASTER_BENCH_START(name) ((void)0)
#define ASTER_BENCH_ADD(field, start) ((void)0)
#define ASTER_BENCH_COUNT(field) ((void)0)
#endif
#endif
