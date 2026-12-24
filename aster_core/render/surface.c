#include "context/context_internal.h"
#include "math/color_internal.h"
#include "render/render_internal.h"
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static void
init_luts(AsterSurfaceState *restrict state)
{
	double tail;
	double norm;

	tail = exp(-4.2);
	norm = 1.25 / (1.0 - tail);
	for (size_t i = 0u; i < ASTER_GLOW_LUT_SIZE; ++i) {
		double d = (double)i / (double)ASTER_GLOW_LUT_SIZE;
		state->glow_lut[i] = (float)((exp(-4.2 * d) - tail) * norm);
	}
	state->glow_lut[ASTER_GLOW_LUT_SIZE] = 0.0f;
}

AsterResult
surface_init(AsterContext *context)
{
	AsterSurfaceState *state;
	size_t surf_w;
	size_t surf_h;
	size_t pixels;

	if (context == NULL)
		return ASTER_ERROR_ARGUMENT;
	state = &context->surface;
	if (state->pixels != NULL)
		return ASTER_ERROR_STATE;

	surf_w = aster_render_surface_width(context);
	surf_h = aster_render_surface_height(context);
	if (surf_w == 0u || surf_h == 0u || surf_h > SIZE_MAX / surf_w)
		return ASTER_ERROR_LIMIT;
	pixels = surf_w * surf_h;
	if (pixels > SIZE_MAX / (3u * sizeof(float)))
		return ASTER_ERROR_LIMIT;
	state->pixels = (float(*)[3])malloc(pixels * 3u * sizeof(float));
	if (state->pixels == NULL)
		return ASTER_ERROR_MEMORY;

	state->width = aster_render_width(context);
	state->height = aster_render_height(context);
	state->camera_x = 0.0;
	state->camera_y = 0.0;
	state->camera_zoom = 1.0;
	init_luts(state);
	return ASTER_OK;
}



void
surface_shutdown(AsterContext *context)
{
	if (context == NULL)
		return;
	free(context->surface.pixels);
	memset(&context->surface, 0, sizeof(context->surface));
	context->surface.camera_zoom = 1.0;
}

void
surface_clear(AsterContext *context, AsterColor color)
{
	AsterSurfaceState *restrict state = aster_surface_state(context);
	size_t surf_w;
	size_t surf_h;
	size_t row_bytes;
	float *first_row;
	AsterLinearRgb linear;

	if (state == NULL || state->pixels == NULL)
		return;

	linear = color_srgb8_to_linear(color);
	surf_w = state->width * ASTER_RENDER_SCALE;
	surf_h = state->height * ASTER_RENDER_SCALE;
	first_row = (float *)state->pixels;

	for (size_t x = 0u; x < surf_w; ++x) {
		first_row[x * 3u + 0u] = linear.r;
		first_row[x * 3u + 1u] = linear.g;
		first_row[x * 3u + 2u] = linear.b;
	}
	row_bytes = surf_w * 3u * sizeof(float);
	for (size_t y = 1u; y < surf_h; ++y) {
		memcpy((unsigned char *)state->pixels + y * row_bytes,
		       first_row,
		       row_bytes);
	}
}
