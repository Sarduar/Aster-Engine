#ifndef ASTER_IMAGE_INTERNAL_H
#define ASTER_IMAGE_INTERNAL_H

#include "aster.h"
#include <stdbool.h>
#include <stddef.h>

struct AsterSurfaceState;

typedef struct AsterImageState {
	void *block;
	float (*bloom_a)[3];
	float (*bloom_b)[3];
	size_t bloom_width;
	size_t bloom_height;
} AsterImageState;

typedef struct AsterImageRuntime {
	unsigned char *rgb_buffer;
	int *bx0;
	int *bx1;
	float *bwx;
	int *by0;
	int *by1;
	float *bwy;
} AsterImageRuntime;

AsterResult image_init(AsterContext *context);
void image_shutdown(AsterContext *context);
AsterResult image_resolve(AsterContext *context, AsterImageView *view);
void image_process_init(AsterImageRuntime *runtime,
			size_t width,
			size_t height,
			size_t bloom_width,
			size_t bloom_height);
void image_process_resolve(const struct AsterSurfaceState *surface,
			   AsterImageState *state);

#endif
