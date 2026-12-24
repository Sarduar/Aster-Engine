#ifndef ASTER_RENDER_INTERNAL_H
#define ASTER_RENDER_INTERNAL_H

#include "aster.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define ASTER_RENDER_SCALE 2u
#define ASTER_BLOOM_SCALE 4u
#define ASTER_RENDER_DEFAULT_WIDTH 1280u
#define ASTER_RENDER_DEFAULT_HEIGHT 720u
#define IMG_MAX_POLY 64
#define ASTER_GLOW_LUT_SIZE 256u

static inline size_t aster_context_render_width(const AsterContext *context);
static inline size_t aster_context_render_height(const AsterContext *context);

static inline size_t
aster_render_width(const AsterContext *context)
{
	size_t width = aster_context_render_width(context);
	return width != 0u ? width : (size_t)ASTER_RENDER_DEFAULT_WIDTH;
}

static inline size_t
aster_render_height(const AsterContext *context)
{
	size_t height = aster_context_render_height(context);
	return height != 0u ? height : (size_t)ASTER_RENDER_DEFAULT_HEIGHT;
}

static inline size_t
aster_render_surface_width(const AsterContext *context)
{
	size_t width = aster_render_width(context);
	return width > SIZE_MAX / ASTER_RENDER_SCALE
		       ? 0u
		       : width * ASTER_RENDER_SCALE;
}

static inline size_t
aster_render_surface_height(const AsterContext *context)
{
	size_t height = aster_render_height(context);
	return height > SIZE_MAX / ASTER_RENDER_SCALE
		       ? 0u
		       : height * ASTER_RENDER_SCALE;
}

static inline size_t
aster_render_bloom_width(const AsterContext *context)
{
	size_t width = aster_render_width(context);
	return (width + ASTER_BLOOM_SCALE - 1u) / ASTER_BLOOM_SCALE;
}

static inline size_t
aster_render_bloom_height(const AsterContext *context)
{
	size_t height = aster_render_height(context);
	return (height + ASTER_BLOOM_SCALE - 1u) / ASTER_BLOOM_SCALE;
}

struct AsterFrame {
	AsterParticle *particles;
	size_t count;
	size_t capacity;
	size_t frame_index;
	size_t total_frames;
	double time;
	double duration;
	AsterResult status;
};

#define ASTER_INITIAL_PARTICLE_CAPACITY 256u

typedef struct {
	double x;
	double y;
	double radius;
	double scale;
	AsterColor center;
	AsterColor edge;
	int steps;
} AsterRadialStyle;

typedef struct AsterSurfaceState {
	float (*pixels)[3];
	float glow_lut[ASTER_GLOW_LUT_SIZE + 1u];
	double camera_x;
	double camera_y;
	double camera_zoom;
	size_t width;
	size_t height;
} AsterSurfaceState;

static inline AsterSurfaceState *aster_surface_state(AsterContext *context);

static inline int
surface_clamp_int(int value, int lo, int hi)
{
	if (value < lo)
		return lo;
	if (value > hi)
		return hi;
	return value;
}

static inline float
surface_glow_falloff(const AsterSurfaceState *state, double dist_sq)
{
	double scaled;
	size_t idx;
	float frac;
	if (dist_sq <= 0.0)
		return state->glow_lut[0];
	if (dist_sq >= 1.0)
		return 0.0f;
	scaled = dist_sq * (double)ASTER_GLOW_LUT_SIZE;
	idx = (size_t)scaled;
	frac = (float)(scaled - (double)idx);
	return state->glow_lut[idx] +
	       (state->glow_lut[idx + 1u] - state->glow_lut[idx]) * frac;
}

AsterResult aster_render_particles(AsterContext *context,
				   const AsterConfig *config,
				   AsterFrame *frame);

/* Surface state and 2D camera projection. */
AsterResult surface_init(AsterContext *context);
void surface_shutdown(AsterContext *context);
void surface_clear(AsterContext *context, AsterColor color);
AsterResult
surface_set_camera(AsterContext *context, double x, double y, double zoom);
double surface_scale(AsterContext *context);
int surface_screen_x(AsterContext *context, double x);
int surface_screen_y(AsterContext *context, double y);

#endif
