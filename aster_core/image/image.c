#include "context/context_internal.h"
#include "image/image_internal.h"
#include "render/render_internal.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static bool
size_add(size_t a, size_t b, size_t *result)
{
	if (a > SIZE_MAX - b)
		return false;
	*result = a + b;
	return true;
}

static bool
size_multiply(size_t a, size_t b, size_t *result)
{
	if (b != 0u && a > SIZE_MAX / b)
		return false;
	*result = a * b;
	return true;
}

static bool
size_align16(size_t value, size_t *result)
{
	size_t remainder = value % 16u;
	return size_add(value, remainder == 0u ? 0u : 16u - remainder, result);
}

AsterResult
image_init(AsterContext *context)
{
	AsterImageState *state;
	size_t width;
	size_t height;
	size_t bw;
	size_t bh;
	size_t bloom_pixels;
	size_t surface_pixels;
	size_t bloom_bytes;
	size_t rgb_bytes;
	size_t table_entries;
	size_t table_bytes;
	size_t runtime_bytes;
	size_t aligned_bloom_bytes;
	size_t aligned_rgb_bytes;
	size_t aligned_table_bytes;
	size_t total_bytes;
	unsigned char *base;
	size_t offset;
	AsterImageRuntime *rt;

	if (context == NULL)
		return ASTER_ERROR_ARGUMENT;
	state = aster_image_state(context);
	if (state->block != NULL)
		return ASTER_ERROR_STATE;

	width = aster_render_width(context);
	height = aster_render_height(context);
	bw = aster_render_bloom_width(context);
	bh = aster_render_bloom_height(context);
	if (width == 0u || height == 0u || bw == 0u || bh == 0u)
		return ASTER_ERROR_LIMIT;
	if (!size_multiply(bw, bh, &bloom_pixels) ||
	    !size_multiply(bloom_pixels, sizeof(float[3]), &bloom_bytes) ||
	    !size_multiply(width, height, &surface_pixels) ||
	    !size_multiply(surface_pixels, 3u, &rgb_bytes) ||
	    !size_add(width, height, &table_entries) ||
	    !size_multiply(table_entries,
			   sizeof(int) * 2u + sizeof(float),
			   &table_bytes) ||
	    !size_align16(sizeof(AsterImageRuntime), &runtime_bytes) ||
	    !size_align16(bloom_bytes, &aligned_bloom_bytes) ||
	    !size_align16(rgb_bytes, &aligned_rgb_bytes) ||
	    !size_align16(table_bytes, &aligned_table_bytes)) {
		return ASTER_ERROR_LIMIT;
	}

	total_bytes = runtime_bytes;
	if (!size_add(total_bytes, aligned_bloom_bytes, &total_bytes) ||
	    !size_add(total_bytes, aligned_bloom_bytes, &total_bytes) ||
	    !size_add(total_bytes, aligned_rgb_bytes, &total_bytes) ||
	    !size_add(total_bytes, aligned_table_bytes, &total_bytes)) {
		return ASTER_ERROR_LIMIT;
	}

	base = (unsigned char *)malloc(total_bytes);
	if (base == NULL)
		return ASTER_ERROR_MEMORY;
	memset(base, 0, total_bytes);

	offset = 0u;
	rt = (AsterImageRuntime *)(base + offset);
	offset += runtime_bytes;

	state->bloom_a = (float(*)[3])(base + offset);
	offset += aligned_bloom_bytes;

	state->bloom_b = (float(*)[3])(base + offset);
	offset += aligned_bloom_bytes;

	rt->rgb_buffer = base + offset;
	offset += aligned_rgb_bytes;

	rt->bx0 = (int *)(base + offset);
	rt->bx1 = rt->bx0 + width;
	rt->by0 = rt->bx1 + width;
	rt->by1 = rt->by0 + height;
	rt->bwx = (float *)(rt->by1 + height);
	rt->bwy = rt->bwx + width;

	state->block = base;
	state->bloom_width = bw;
	state->bloom_height = bh;

	image_process_init(rt, width, height, bw, bh);
	return ASTER_OK;
}

void
image_shutdown(AsterContext *context)
{
	AsterImageState *state;
	if (context == NULL)
		return;
	state = aster_image_state(context);
	free(state->block);
	memset(state, 0, sizeof(*state));
}

AsterResult
image_resolve(AsterContext *context, AsterImageView *view)
{
	const AsterSurfaceState *surface;
	AsterImageState *state;
	AsterImageRuntime *runtime;

	if (context == NULL || view == NULL)
		return ASTER_ERROR_ARGUMENT;
	surface = aster_surface_state(context);
	state = aster_image_state(context);
	if (surface->pixels == NULL || state->block == NULL)
		return ASTER_ERROR_STATE;

	runtime = (AsterImageRuntime *)state->block;
	image_process_resolve(surface, state);
	view->pixels = runtime->rgb_buffer;
	view->width = surface->width;
	view->height = surface->height;
	view->stride = surface->width * 3u;
	return ASTER_OK;
}
