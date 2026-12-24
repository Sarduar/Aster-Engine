#define ASTER_TEST_ALLOCATOR_IMPLEMENTATION
#include "test_allocator.h"
#include <stdlib.h>

static size_t allocations_before_failure = (size_t)-1;
static size_t live_blocks;

static int
should_fail(void)
{
	if (allocations_before_failure == (size_t)-1)
		return 0;
	if (allocations_before_failure == 0u)
		return 1;
	--allocations_before_failure;
	return 0;
}

void
aster_test_allocator_fail_after(size_t successful_allocations)
{
	allocations_before_failure = successful_allocations;
}

void
aster_test_allocator_disable_failures(void)
{
	allocations_before_failure = (size_t)-1;
}

void *
aster_test_malloc(size_t size)
{
	void *pointer;
	if (should_fail())
		return NULL;
	pointer = malloc(size);
	if (pointer != NULL)
		++live_blocks;
	return pointer;
}

void *
aster_test_calloc(size_t count, size_t size)
{
	void *pointer;
	if (should_fail())
		return NULL;
	pointer = calloc(count, size);
	if (pointer != NULL)
		++live_blocks;
	return pointer;
}

void *
aster_test_realloc(void *pointer, size_t size)
{
	void *replacement;
	if (should_fail())
		return NULL;
	replacement = realloc(pointer, size);
	if (replacement != NULL && pointer == NULL)
		++live_blocks;
	return replacement;
}

void
aster_test_free(void *pointer)
{
	if (pointer == NULL)
		return;
	if (live_blocks > 0u)
		--live_blocks;
	free(pointer);
}

size_t
aster_test_allocator_live_blocks(void)
{
	return live_blocks;
}
