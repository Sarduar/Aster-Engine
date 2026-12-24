#include "../../tools/bench_profile.h"
#include "context/context_internal.h"
#include "render/raster/internal.h"
#include "render/render_internal.h"
#include <math.h>
#include <stdlib.h>

typedef struct {
	AsterVec2 screen;
	double depth;
	double radius;
	double glow_radius;
	AsterColor body;
	AsterColor glow;
} ProjectedParticle;

static double
clamp_unit(double value)
{
	return fmin(1.0, fmax(0.0, value));
}

static AsterColor
apply_alpha(AsterColor color, double alpha)
{
	color.a = (unsigned char)((double)color.a * alpha + 0.5);
	return color;
}

static AsterResult
reserve_particles(AsterFrame *frame, size_t required)
{
	size_t capacity;
	AsterParticle *replacement;

	if (required <= frame->capacity)
		return ASTER_OK;
	capacity = frame->capacity;
	while (capacity < required) {
		if (capacity == 0u ||
		    capacity > (size_t)ASTER_MAX_PARTICLES / 2u) {
			capacity = (size_t)ASTER_MAX_PARTICLES;
			break;
		}
		capacity *= 2u;
	}
	if (capacity < required || capacity > SIZE_MAX / sizeof(*replacement)) {
		return ASTER_ERROR_LIMIT;
	}

	replacement = (AsterParticle *)realloc(
		frame->particles, capacity * sizeof(*replacement));
	if (replacement == NULL)
		return ASTER_ERROR_MEMORY;
	frame->particles = replacement;
	frame->capacity = capacity;
	return ASTER_OK;
}

AsterParticle
aster_particle_make(double x, double y, double z, double size, AsterColor color)
{
	return (AsterParticle){x, y, z, size, 1.0, 0.0, color};
}

AsterResult
aster_particle(AsterFrame *frame, AsterParticle particle)
{
	if (frame == NULL)
		return ASTER_ERROR_ARGUMENT;
	if (frame->status != ASTER_OK)
		return frame->status;
	if (!isfinite(particle.x) || !isfinite(particle.y) ||
	    !isfinite(particle.z) || !isfinite(particle.size) ||
	    !isfinite(particle.alpha) || !isfinite(particle.glow) ||
	    particle.size <= 0.0) {
		frame->status = ASTER_ERROR_ARGUMENT;
		return frame->status;
	}
	if (frame->count >= (size_t)ASTER_MAX_PARTICLES) {
		frame->status = ASTER_ERROR_LIMIT;
		return frame->status;
	}
	frame->status = reserve_particles(frame, frame->count + 1u);
	if (frame->status != ASTER_OK)
		return frame->status;
	particle.alpha = clamp_unit(particle.alpha);
	particle.glow = fmax(0.0, particle.glow);
	frame->particles[frame->count++] = particle;
	return ASTER_OK;
}

static void
sort_projected_particles(ProjectedParticle *items, size_t count)
{
	size_t gap = count;
	bool swapped = true;

	while (gap > 1u || swapped) {
		gap = (gap * 10u) / 13u;
		if (gap < 1u)
			gap = 1u;
		swapped = false;
		for (size_t i = 0u; i + gap < count; ++i) {
			if (items[i].depth < items[i + gap].depth) {
				ProjectedParticle tmp = items[i];
				items[i] = items[i + gap];
				items[i + gap] = tmp;
				swapped = true;
			}
		}
	}
}

static AsterResult
project_particles(const AsterSurfaceState *state,
		  const AsterFrame *frame,
		  const AsterConfig *config,
		  double focal_pixels,
		  ProjectedParticle **out_particles,
		  size_t *out_count)
{
	ProjectedParticle *projected;
	size_t visible = 0u;
	double scale_x = 2.0 * state->camera_zoom / (double)state->width;
	double scale_y = -2.0 * state->camera_zoom / (double)state->height;
	double camera_x = (config->camera_x - state->camera_x) * scale_x;
	double camera_y = (config->camera_y - state->camera_y) * scale_y;
	double pixel_width = (double)(state->width * ASTER_RENDER_SCALE);
	double pixel_height = (double)(state->height * ASTER_RENDER_SCALE);

	if (frame->count > SIZE_MAX / sizeof(*projected))
		return ASTER_ERROR_LIMIT;
	projected =
		(ProjectedParticle *)malloc(frame->count * sizeof(*projected));
	if (projected == NULL)
		return ASTER_ERROR_MEMORY;

	for (size_t i = 0u; i < frame->count; ++i) {
		const AsterParticle *particle = &frame->particles[i];
		double z = fmax(0.0, particle->z);
		double relative_z = z / config->focal;
		double depth = relative_z + 1.0;
		double clip_x = scale_x * particle->x + camera_x * depth;
		double clip_y = -scale_y * particle->y + camera_y * depth;
		AsterVec2 screen;
		double radius;

		if (!isfinite(depth) || !isfinite(clip_x) ||
		    !isfinite(clip_y) || depth <= 1e-6)
			continue;
		screen.x = (clip_x / depth + 1.0) * 0.5 * pixel_width;
		screen.y = (1.0 - clip_y / depth) * 0.5 * pixel_height;
		if (!isfinite(screen.x) || !isfinite(screen.y))
			continue;

		radius = fmax(0.7, (particle->size * focal_pixels) / depth);
		projected[visible++] = (ProjectedParticle){
			.screen = screen, .depth = depth, .radius = radius,
			.glow_radius = particle->glow > 0.0
						 ? radius * (2.5 + particle->glow) : 0.0,
			.body = apply_alpha(particle->color, particle->alpha),
			.glow = apply_alpha(particle->color,
						     particle->alpha * fmin(1.0, particle->glow))};
	}

	*out_particles = projected;
	*out_count = visible;
	return ASTER_OK;
}

AsterResult
aster_render_particles(AsterContext *context,
		       const AsterConfig *config,
		       AsterFrame *frame)
{
	AsterSurfaceState *state = aster_surface_state(context);
	ProjectedParticle *projected = NULL;
	size_t visible = 0u;
	AsterResult result;
	double focal_pixels;

	if (context == NULL || config == NULL || frame == NULL)
		return ASTER_ERROR_ARGUMENT;
	if (state == NULL || state->pixels == NULL)
		return ASTER_ERROR_STATE;
	if (frame->count == 0u)
		return ASTER_OK;

	focal_pixels = state->camera_zoom * (double)ASTER_RENDER_SCALE;

	ASTER_BENCH_START(project_start);
	result = project_particles(
		state, frame, config, focal_pixels, &projected, &visible);
	ASTER_BENCH_ADD(particle_project, project_start);
	ASTER_BENCH_COUNT(particle_calls);
	if (result == ASTER_OK) {
		if (visible > 1u) {
			ASTER_BENCH_START(sort_start);
			sort_projected_particles(projected, visible);
			ASTER_BENCH_ADD(particle_sort, sort_start);
		}
		for (size_t i = 0u; i < visible; ++i) {
			if (projected[i].glow_radius > 0.0) {
				raster_glow(state,
					    projected[i].screen.x,
					    projected[i].screen.y,
					    projected[i].glow_radius,
					    projected[i].glow);
			}
			raster_circle(state,
				      projected[i].screen.x,
				      projected[i].screen.y,
				      projected[i].radius,
				      projected[i].body);
		}
	}

	free(projected);
	return result;
}
