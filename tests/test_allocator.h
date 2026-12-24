#ifndef ASTER_TEST_ALLOCATOR_H
#define ASTER_TEST_ALLOCATOR_H

#include <stddef.h>
#include <stdlib.h>

void *aster_test_malloc(size_t size);
void *aster_test_calloc(size_t count, size_t size);
void *aster_test_realloc(void *pointer, size_t size);
void aster_test_free(void *pointer);
void aster_test_allocator_fail_after(size_t successful_allocations);
void aster_test_allocator_disable_failures(void);
size_t aster_test_allocator_live_blocks(void);

#ifndef ASTER_TEST_ALLOCATOR_IMPLEMENTATION
#define malloc(size) aster_test_malloc(size)
#define calloc(count, size) aster_test_calloc((count), (size))
#define realloc(pointer, size) aster_test_realloc((pointer), (size))
#define free(pointer) aster_test_free(pointer)
#endif

#endif
