#include "aster.h"
#include "context/context_internal.h"
#include "math/color_internal.h"
#include "render/raster/internal.h"
#include "test_assert.h"
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

static AsterResult
calculate_one(AsterContext *context,
	      AsterFrame *frame,
	      double t,
	      void *userdata)
{
	AsterParticle particle = aster_particle_make(10.0 * cos(t),
						     8.0 * sin(t),
						     100.0,
						     5.0,
						     aster_rgb(255, 180, 90));
	(void)context;
	(void)userdata;
	return aster_particle(frame, particle);
}
static AsterResult
calculate_bad_alpha(AsterContext *context,
		    AsterFrame *frame,
		    double t,
		    void *userdata)
{
	AsterParticle particle = aster_particle_make(
		0.0, 0.0, 0.0, 1.0, aster_rgb(255, 255, 255));
	(void)context;
	(void)t;
	(void)userdata;
	particle.alpha = NAN;
	(void)aster_particle(frame, particle);
	return ASTER_OK;
}
static AsterResult
calculate_overflow(AsterContext *context,
		   AsterFrame *frame,
		   double t,
		   void *userdata)
{
	AsterParticle particle = aster_particle_make(
		0.0, 0.0, 0.0, 1.0, aster_rgb(255, 255, 255));
	(void)context;
	(void)t;
	(void)userdata;
	for (size_t i = 0; i <= ASTER_MAX_PARTICLES; ++i)
		(void)aster_particle(frame, particle);
	return ASTER_OK;
}

static AsterResult
calculate_radial_equivalence(AsterContext *context,
			     AsterFrame *frame,
			     double t,
			     void *userdata)
{
	AsterSurfaceState *state = aster_surface_state(context);
	const AsterColor center = aster_rgba(74, 91, 128, 137);
	const AsterColor edge = aster_rgba(9, 17, 38, 31);
	const double cx = 33.25;
	const double cy = 31.5;
	const double radius = 18.0;
	const int steps = 9;
	float *initial;
	float *optimized;
	float *current;
	size_t pixel_bytes;
	(void)frame;
	(void)t;
	(void)userdata;

	if (state == NULL || state->pixels == NULL)
		return ASTER_ERROR_CALLBACK;
	current = (float *)state->pixels;
	pixel_bytes = state->width * ASTER_RENDER_SCALE * state->height *
		      ASTER_RENDER_SCALE * 3u * sizeof(float);
	initial = (float *)malloc(pixel_bytes);
	optimized = (float *)malloc(pixel_bytes);
	if (initial == NULL || optimized == NULL) {
		free(initial);
		free(optimized);
		return ASTER_ERROR_MEMORY;
	}

	memcpy(initial, state->pixels, pixel_bytes);
	{
		const AsterRadialStyle style = {
			cx, cy, radius, 1.0, center, edge, steps};
		raster_radial(state, &style);
	}
	memcpy(optimized, state->pixels, pixel_bytes);
	memcpy(state->pixels, initial, pixel_bytes);
	for (int step = steps; step >= 1; --step) {
		double scale = (double)step / (double)steps;
		AsterColor color =
			aster_color_lerp(center, edge, scale * scale);
		raster_circle(state, cx, cy, radius * scale, color);
	}
	for (size_t i = 0u; i < pixel_bytes / sizeof(*optimized); ++i) {
		if (fabsf(optimized[i] - current[i]) > 1e-5f) {
			free(initial);
			free(optimized);
			return ASTER_ERROR_CALLBACK;
		}
	}

	free(initial);
	free(optimized);
	return ASTER_OK;
}
static AsterResult
calculate_triangle_shared_edge(AsterContext *context,
			       AsterFrame *frame,
			       double time_seconds,
			       void *userdata)
{
	AsterSurfaceState *state = aster_surface_state(context);
	size_t width;
	float actual;
	(void)frame;
	(void)time_seconds;
	(void)userdata;

	if (state == NULL || state->pixels == NULL)
		return ASTER_ERROR_CALLBACK;
	surface_clear(context, aster_rgb(0, 0, 0));
	raster_triangle(state,
			(AsterVec2){2.0, 2.0},
			(AsterVec2){6.0, 2.0},
			(AsterVec2){6.0, 6.0},
			aster_rgba(255, 255, 255, 128));
	raster_triangle(state,
			(AsterVec2){2.0, 2.0},
			(AsterVec2){6.0, 6.0},
			(AsterVec2){2.0, 6.0},
			aster_rgba(255, 255, 255, 128));
	width = state->width * ASTER_RENDER_SCALE;
	actual = state->pixels[(size_t)3u * width + 3u][0];
	return fabsf(actual - (128.0f / 255.0f)) < 1e-6f ? ASTER_OK
							 : ASTER_ERROR_CALLBACK;
}

static void
test_triangle_shared_edge(void)
{
	AsterConfig config = aster_config_make(16u, 16u, 1, 1.0);
	config.frame_count = 1;
	assert(aster_render(&config, calculate_triangle_shared_edge, NULL) ==
	       ASTER_OK);
}

static AsterResult
calculate_polygon_coverage(AsterContext *context,
			   AsterFrame *frame,
			   double t,
			   void *userdata)
{
	AsterSurfaceState *state = aster_surface_state(context);
	AsterVec2 points[4] = {
		{20.25, 20.0}, {23.5, 20.0}, {23.5, 21.0}, {20.25, 21.0}};
	size_t width;
	float *pixels;
	(void)frame;
	(void)t;
	(void)userdata;

	if (state == NULL || state->pixels == NULL)
		return ASTER_ERROR_CALLBACK;
	surface_clear(context, aster_rgb(0, 0, 0));
	raster_polygon(state, points, 4, aster_rgb(255, 255, 255), true, 1);
	width = state->width * ASTER_RENDER_SCALE;
	pixels = (float *)state->pixels;
	assert(fabsf(pixels[((size_t)20 * width + 20u) * 3u] - 0.75f) < 1e-6f);
	assert(fabsf(pixels[((size_t)20 * width + 21u) * 3u] - 1.0f) < 1e-6f);
	assert(fabsf(pixels[((size_t)20 * width + 22u) * 3u] - 1.0f) < 1e-6f);
	assert(fabsf(pixels[((size_t)20 * width + 23u) * 3u] - 0.5f) < 1e-6f);
	assert(fabsf(pixels[((size_t)20 * width + 24u) * 3u]) < 1e-6f);
	return ASTER_OK;
}
static AsterResult
calculate_invalid_raster_inputs(AsterContext *context,
				AsterFrame *frame,
				double t,
				void *userdata)
{
	AsterSurfaceState *state = aster_surface_state(context);
	(void)frame;
	(void)t;
	(void)userdata;

	if (state == NULL || state->pixels == NULL)
		return ASTER_ERROR_CALLBACK;
	raster_glow(state, NAN, 10.0, 4.0, aster_rgb(255, 255, 255));
	raster_glow(state, DBL_MAX, 10.0, 4.0, aster_rgb(255, 255, 255));
	raster_circle(state, DBL_MAX, 10.0, 4.0, aster_rgb(255, 255, 255));
	img_ellipse(context, aster_vec2(0.0, 0.0), aster_vec2(NAN, 2.0),
		    aster_rgb(255, 255, 255), true, 1);
	img_ellipse(context, aster_vec2(0.0, 0.0), aster_vec2(-1.0, 2.0),
		    aster_rgb(255, 255, 255), true, 1);
	img_fillcircle(context, aster_rgb(255, 255, 255),
		       aster_vec2(0.0, 0.0), NAN);
	img_fillcircle(context, aster_rgb(255, 255, 255),
		       aster_vec2(0.0, 0.0), -1.0);
	img_fillcircle(context, aster_rgb(255, 255, 255),
		       aster_vec2(0.0, 0.0), INFINITY);
	img_glow(context, aster_vec2(0.0, 0.0), NAN,
		 aster_rgb(255, 255, 255));
	img_glow(context, aster_vec2(0.0, 0.0), -1.0,
		 aster_rgb(255, 255, 255));
	raster_ellipse(
		state, NAN, 10.0, 4.0, 3.0, aster_rgb(255, 255, 255), true, 1);
	raster_triangle(state,
			(AsterVec2){NAN, 0.0},
			(AsterVec2){1.0, 2.0},
			(AsterVec2){3.0, 4.0},
			aster_rgb(255, 255, 255));
	raster_triangle(state,
			(AsterVec2){DBL_MAX, 0.0},
			(AsterVec2){0.0, 2.0},
			(AsterVec2){3.0, 4.0},
			aster_rgb(255, 255, 255));
	{
		AsterVec2 invalid_points[IMG_MAX_POLY + 1] = {{0.0, 0.0}};
		invalid_points[1].x = NAN;
		raster_polygon(state,
			       invalid_points,
			       3,
			       aster_rgb(255, 255, 255),
			       true,
			       1);
		raster_polygon(state,
			       invalid_points,
			       IMG_MAX_POLY + 1,
			       aster_rgb(255, 255, 255),
			       true,
			       1);
		invalid_points[1].x = DBL_MAX;
		raster_polygon(state,
			       invalid_points,
			       3,
			       aster_rgb(255, 255, 255),
			       true,
			       1);
	}
	for (size_t i = 0u;
	     i < state->width * ASTER_RENDER_SCALE * state->height *
		 ASTER_RENDER_SCALE;
	     ++i) {
		if (state->pixels[i][0] != 0.0f || state->pixels[i][1] != 0.0f ||
		    state->pixels[i][2] != 0.0f)
			return ASTER_ERROR_CALLBACK;
	}
	return ASTER_OK;
}

static AsterResult
calculate_memory_error(AsterContext *context,
		       AsterFrame *frame,
		       double t,
		       void *userdata)
{
	(void)frame;
	(void)context;
	(void)t;
	(void)userdata;
	return ASTER_ERROR_MEMORY;
}
static AsterResult
calculate_invalid_status(AsterContext *context,
			 AsterFrame *frame,
			 double t,
			 void *userdata)
{
	(void)frame;
	(void)context;
	(void)t;
	(void)userdata;
	return (AsterResult)1;
}
static void
test_duration_limits(void)
{
	AsterConfig config = aster_config_make(32u, 24u, 60, 1.0);

	assert(config.frame_count == 60);
	aster_config_set_duration(&config, DBL_MAX);
	assert(config.frame_count == INT_MAX);
	aster_config_set_duration(&config, 0.0001);
	assert(config.frame_count == 1);
}

static AsterResult
calculate_extreme_line_clip(AsterContext *context,
			    AsterFrame *frame,
			    double time_seconds,
			    void *userdata)
{
	AsterSurfaceState *state = aster_surface_state(context);
	size_t width;
	size_t y;
	size_t lit = 0u;
	(void)frame;
	(void)time_seconds;
	(void)userdata;

	if (state == NULL || state->pixels == NULL)
		return ASTER_ERROR_CALLBACK;
	surface_clear(context, aster_rgb(0, 0, 0));
	raster_line(state,
		    -100000000,
		    10,
		    100000000,
		    10,
		    aster_rgb(255, 255, 255),
		    1);
	width = state->width * ASTER_RENDER_SCALE;
	y = 10u;
	for (size_t x = 0u; x < width; ++x) {
		if (state->pixels[y * width + x][0] > 0.0f)
			++lit;
	}
	return lit == width ? ASTER_OK : ASTER_ERROR_CALLBACK;
}

static void
test_extreme_line_clip(void)
{
	AsterConfig config = aster_config_make(16u, 16u, 1, 1.0);
	config.frame_count = 1;
	assert(aster_render(&config, calculate_extreme_line_clip, NULL) ==
	       ASTER_OK);
}

static void
test_raster_span_bounds(void)
{
	float row[9] = {0.0f};
	PremulColor colour = {0.25f, 0.5f, 0.75f, 1.0f, 0.0f};

	blend_span(row, 3, -4, 1, colour);
	assert(row[0] == 0.25f && row[1] == 0.5f && row[2] == 0.75f);
	assert(row[3] == 0.25f && row[4] == 0.5f && row[5] == 0.75f);
	assert(row[6] == 0.0f && row[7] == 0.0f && row[8] == 0.0f);

	blend_pixel_aa(row, 3, 3, colour, 1.0f);
	blend_pixel_aa(row, 3, -1, colour, 1.0f);
	assert(row[6] == 0.0f && row[7] == 0.0f && row[8] == 0.0f);
}

static void
test_math(void)
{
	AsterVec2 a = aster_vec2(3.0, 4.0);
	AsterVec2 b = aster_vec2(1.0, -2.0);
	AsterVec2 c = aster_vec2_add(a, b);
	AsterVec2 d = aster_vec2_rotate(aster_vec2(1.0, 0.0),
					aster_degrees_to_radians(90.0));
	AsterRng rng1 = aster_rng_seed(1234u);
	AsterRng rng2 = aster_rng_seed(1234u);
	uint32_t random_u32_a = 0u;
	uint32_t random_u32_b = 0u;
	double random_a = 0.0;
	double random_b = 0.0;
	double noise_a = 0.0;
	double noise_b = 0.0;
	double scalar_result = -1.0;
	assert(aster_clamp(4.0, 0.0, 1.0) == 1.0);
	assert(aster_lerp(0.0, 10.0, 0.5, &scalar_result) == ASTER_OK);
	assert(scalar_result == 5.0);
	assert(aster_inverse_lerp(0.0, 10.0, 2.5, &scalar_result) == ASTER_OK);
	assert(scalar_result == 0.25);
	assert(aster_smoothstep(0.0, 1.0, 0.5, &scalar_result) == ASTER_OK);
	assert(scalar_result > 0.0);
	scalar_result = 123.0;
	assert(aster_inverse_lerp(2.0, 2.0, 2.0, &scalar_result) ==
	       ASTER_ERROR_ARGUMENT);
	assert(scalar_result == 123.0);
	assert(aster_lerp(0.0, INFINITY, 0.5, &scalar_result) ==
	       ASTER_ERROR_ARGUMENT);
	assert(scalar_result == 123.0);
	assert(aster_smoothstep(1.0, 1.0, 0.5, &scalar_result) ==
	       ASTER_ERROR_ARGUMENT);
	assert(scalar_result == 123.0);
	assert(fabs(aster_vec2_length(a) - 5.0) < 1e-9);
	assert(isfinite(aster_vec2_length(aster_vec2(1e200, 1e200))));
	assert(fabs(aster_vec2_dot(a, b) - (-5.0)) < 1e-9);
	assert(fabs(c.x - 4.0) < 1e-9 && fabs(c.y - 2.0) < 1e-9);
	assert(fabs(d.x) < 1e-9 && fabs(d.y - 1.0) < 1e-9);
	assert(aster_rng_u32(&rng1, &random_u32_a) == ASTER_OK);
	assert(aster_rng_u32(&rng2, &random_u32_b) == ASTER_OK);
	assert(random_u32_a == random_u32_b);
	assert(aster_rng_double(&rng1, &random_a) == ASTER_OK);
	assert(aster_rng_double(&rng2, &random_b) == ASTER_OK);
	assert(fabs(random_a - random_b) < 1e-12);
	assert(aster_rng_range(&rng1, -DBL_MAX, DBL_MAX, &random_a) ==
	       ASTER_OK);
	assert(isfinite(random_a));
	{
		AsterRng before = rng1;
		random_u32_a = 0x12345678u;
		assert(aster_rng_u32(NULL, &random_u32_a) ==
		       ASTER_ERROR_ARGUMENT);
		assert(random_u32_a == 0x12345678u);
		assert(aster_rng_u32(&rng1, NULL) == ASTER_ERROR_ARGUMENT);
		assert(rng1.state == before.state);
		assert(aster_rng_range(&rng1, NAN, 1.0, &random_a) ==
		       ASTER_ERROR_ARGUMENT);
		assert(rng1.state == before.state);
	}
	assert(aster_noise1(1.25, 99u, &noise_a) == ASTER_OK);
	assert(aster_noise1(1.25, 99u, &noise_b) == ASTER_OK);
	assert(fabs(noise_a - noise_b) < 1e-12);
	noise_a = 42.0;
	assert(aster_noise1(DBL_MAX, 99u, &noise_a) == ASTER_ERROR_LIMIT);
	assert(noise_a == 42.0);
	assert(aster_noise2(-DBL_MAX, 0.0, 99u, &noise_a) == ASTER_ERROR_LIMIT);
	assert(noise_a == 42.0);
	assert(aster_noise1(NAN, 99u, &noise_a) == ASTER_ERROR_ARGUMENT);
	assert(noise_a == 42.0);

	/* Extreme-value checks for the public mathematics helpers. */
	{
		AsterVec2 projection;
		assert(isnan(aster_vec2(NAN, 1.0).x));
		assert(aster_lerp(-DBL_MAX, DBL_MAX, 0.5, &scalar_result) ==
		       ASTER_OK);
		assert(scalar_result == 0.0);
		assert(aster_inverse_lerp(
			       -DBL_MAX, DBL_MAX, 0.0, &scalar_result) ==
		       ASTER_OK);
		assert(scalar_result == 0.5);
		assert(aster_vec2_project(aster_vec2(1e200, 1e200),
					  aster_vec2(1e200, 0.0),
					  &projection) == ASTER_OK);
		assert(isfinite(projection.x) && isfinite(projection.y));
		projection = aster_vec2(9.0, 9.0);
		assert(aster_vec2_project(aster_vec2(1.0, 1.0),
					  aster_vec2(0.0, 0.0),
					  &projection) == ASTER_ERROR_ARGUMENT);
		assert(projection.x == 9.0 && projection.y == 9.0);
		assert(aster_noise1(0x1p62, 99u, &noise_a) == ASTER_OK &&
		       isfinite(noise_a));
		assert(aster_noise1(0x1p63 - 1024.0, 99u, &noise_a) ==
		       ASTER_OK);
		assert(aster_noise1(0x1p63, 99u, &noise_a) ==
		       ASTER_ERROR_LIMIT);
		assert(aster_noise2(-0.000001, 0.000001, 99u, &noise_a) ==
			       ASTER_OK &&
		       isfinite(noise_a));
		assert(aster_noise1(1.0 - 1e-9, 99u, &noise_a) == ASTER_OK);
		assert(aster_noise1(1.0 + 1e-9, 99u, &noise_b) == ASTER_OK);
		assert(fabs(noise_a - noise_b) < 1e-6);
		{
			AsterVec2 n2;
			assert(aster_vec2_normalize(
				       aster_vec2(DBL_MAX, DBL_MAX), &n2) ==
			       ASTER_OK);
			n2 = aster_vec2(7.0, 8.0);
			assert(aster_vec2_normalize(aster_vec2(0.0, 0.0),
						    &n2) ==
			       ASTER_ERROR_ARGUMENT);
			assert(n2.x == 7.0 && n2.y == 8.0);
			AsterVec2 curve2 = aster_vec2(11.0, 12.0);
			AsterVec2 curve3 = aster_vec2(13.0, 14.0);
			assert(aster_bezier2(aster_vec2(0.0, 0.0),
					     aster_vec2(1.0, 2.0),
					     aster_vec2(2.0, 0.0),
					     0.5,
					     &curve2) == ASTER_OK);
			assert(fabs(curve2.x - 1.0) < 1e-12 &&
			       fabs(curve2.y - 1.0) < 1e-12);
			assert(aster_bezier2(aster_vec2(-DBL_MAX, 0.0),
					     aster_vec2(DBL_MAX, 1.0),
					     aster_vec2(-DBL_MAX, 2.0),
					     2.0,
					     &curve2) == ASTER_ERROR_LIMIT);
			assert(curve2.x == 1.0 && curve2.y == 1.0);
			assert(aster_bezier3(aster_vec2(-DBL_MAX, 0.0),
					     aster_vec2(DBL_MAX, 1.0),
					     aster_vec2(-DBL_MAX, 2.0),
					     aster_vec2(DBL_MAX, 3.0),
					     2.0,
					     &curve3) == ASTER_ERROR_LIMIT);
			assert(curve3.x == 13.0 && curve3.y == 14.0);
			assert(aster_bezier3(aster_vec2(0.0, 0.0),
					     aster_vec2(1.0, 0.0),
					     aster_vec2(1.0, 1.0),
					     aster_vec2(2.0, 1.0),
					     NAN,
					     &curve3) == ASTER_ERROR_ARGUMENT);
			assert(curve3.x == 13.0 && curve3.y == 14.0);
			assert(isfinite(n2.x) && isfinite(n2.y));
			assert(isfinite(curve2.x) && isfinite(curve2.y));
			assert(curve3.x == 13.0 && curve3.y == 14.0);
		}
	}
}

static void
test_context(void)
{
	AsterContextConfig config = aster_context_default_config();
	AsterContext *context;
	config.rng_seed = 12345u;
	context = NULL;
	assert(aster_context_create_ex(&config, NULL) == ASTER_ERROR_ARGUMENT);
	assert(aster_context_create_ex(&config, &context) == ASTER_OK);
	assert(context != NULL);
	assert(surface_init(context) == ASTER_OK);
	assert(img_camera(context, 0.0, 0.0, 1.0) == ASTER_OK);
	assert(img_camera(context, NAN, 0.0, 1.0) == ASTER_ERROR_ARGUMENT);
	assert(img_camera(context, 0.0, 0.0, 0.0) == ASTER_ERROR_ARGUMENT);
	{
		AsterFrame frame = {0};
		AsterFrameInfo info = {0};
		frame.time = 0.25;
		frame.duration = 1.0;
		frame.frame_index = 1u;
		frame.total_frames = 3u;
		assert(aster_frame_get_info(&frame, &info) == ASTER_OK);
		assert(info.time == 0.25 && info.duration == 1.0 &&
		       info.progress == 0.5 && info.index == 1u &&
		       info.count == 3u);
		assert(aster_frame_get_info(NULL, &info) ==
		       ASTER_ERROR_ARGUMENT);
	}
	{
		uint32_t first = 0u;
		uint32_t second = 0u;
		AsterContext *same = NULL;
		assert(aster_context_random_u32(context, &first) == ASTER_OK);
		assert(aster_context_create_ex(&config, &same) == ASTER_OK);
		assert(same != NULL);
		assert(aster_context_random_u32(same, &second) == ASTER_OK);
		assert(first == second);
		assert(aster_context_random_u32(NULL, &second) ==
		       ASTER_ERROR_ARGUMENT);
		aster_context_destroy(same);
	}
	aster_context_seed_rng(context, 7u);
	{
		double value = -1.0;
		assert(aster_context_random_double(context, &value) ==
		       ASTER_OK);
		assert(value >= 0.0 && value < 1.0);
	}
	surface_shutdown(context);
	aster_context_destroy(context);
}

typedef struct {
	size_t callbacks;
	bool valid;
} ImageCapture;

static AsterResult
capture_image(const AsterImageView *image, void *userdata)
{
	ImageCapture *capture = (ImageCapture *)userdata;
	if (image == NULL || image->pixels == NULL || image->width != 64u ||
	    image->height != 48u || image->stride != 64u * 3u ||
	    image->frame_count != 2u) {
		capture->valid = false;
		return ASTER_ERROR_CALLBACK;
	}
	{
		size_t bytes = image->stride * image->height;
		bool has_color = false;
		for (size_t i = 0u; i < bytes; ++i) {
			if (image->pixels[i] != 0u) {
				has_color = true;
				break;
			}
		}
		if (!has_color) {
			capture->valid = false;
			return ASTER_ERROR_CALLBACK;
		}
	}
	if (image->frame_index != capture->callbacks ||
	    image->frame_number != 7u + capture->callbacks) {
		capture->valid = false;
		return ASTER_ERROR_CALLBACK;
	}
	++capture->callbacks;
	return ASTER_OK;
}

static AsterResult
calculate_extreme_coordinates(AsterContext *context,
			      AsterFrame *frame,
			      double time_seconds,
			      void *userdata)
{
	AsterVec2 polygon[3] = {
		{DBL_MAX, DBL_MAX}, {-DBL_MAX, DBL_MAX}, {0.0, -DBL_MAX}};
	(void)frame;
	(void)time_seconds;
	(void)userdata;

	img_rect(context,
		 aster_vec2(DBL_MAX, DBL_MAX),
		 aster_vec2(DBL_MAX, DBL_MAX),
		 aster_rgb(255, 255, 255),
		 1,
		 1);
	img_fillcircle(context,
		       aster_rgb(255, 0, 0),
		       aster_vec2(DBL_MAX, DBL_MAX),
		       DBL_MAX);
	img_polygon(context, polygon, 3, aster_rgb(0, 255, 0), 1, 1);
	return ASTER_OK;
}

static void
test_renderer(void)
{
	AsterConfig config = aster_default_config();
	ImageCapture capture = {0u, true};

	assert(aster_particle(
		       NULL,
		       aster_particle_make(0, 0, 0, 1, aster_rgb(1, 2, 3))) ==
	       ASTER_ERROR_ARGUMENT);
	assert(aster_render(NULL, NULL, NULL) == ASTER_ERROR_ARGUMENT);
	config.frame_count = 0;
	assert(aster_render(&config, calculate_one, NULL) ==
	       ASTER_ERROR_CONFIG);
	config = aster_default_config();
	config.focal = NAN;
	assert(aster_render(&config, calculate_one, NULL) ==
	       ASTER_ERROR_CONFIG);
	config = aster_default_config();
	config.start_frame = (unsigned)-1;
	config.frame_count = 2;
	assert(aster_render(&config, calculate_one, NULL) ==
	       ASTER_ERROR_CONFIG);
	config = aster_default_config();
	config.frame_count = 1;
	config.width = (size_t)INT_MAX;
	assert(aster_render(&config, calculate_one, NULL) == ASTER_ERROR_LIMIT);
	config = aster_default_config();
	config.frame_count = 1;
	assert(aster_render(&config, calculate_bad_alpha, NULL) ==
	       ASTER_ERROR_ARGUMENT);
	assert(aster_render(&config, calculate_overflow, NULL) ==
	       ASTER_ERROR_LIMIT);
	assert(aster_render(&config, calculate_memory_error, NULL) ==
	       ASTER_ERROR_MEMORY);
	assert(aster_render(&config, calculate_invalid_status, NULL) ==
	       ASTER_ERROR_CALLBACK);
	assert(aster_render(&config, calculate_extreme_coordinates, NULL) ==
	       ASTER_OK);

	config = aster_config_make(64u, 48u, 10, 0.2);
	config.start_frame = 7u;
	assert(aster_render_frames(
		       &config, calculate_one, NULL, capture_image, &capture) ==
	       ASTER_OK);
	assert(capture.valid && capture.callbacks == 2u);
}

static AsterResult
calculate_2d_primitives(AsterContext *context,
			AsterFrame *frame,
			double time_seconds,
			void *userdata)
{
	AsterSurfaceState *state = aster_surface_state(context);
	size_t pixel_count;
	size_t red_pixels = 0u;
	size_t blue_pixels = 0u;
	size_t lit_pixels = 0u;
	size_t white_pixels = 0u;
	AsterLinearRgb expected_red;
	AsterLinearRgb expected_blue;
	(void)frame;
	(void)time_seconds;
	(void)userdata;

	if (state == NULL || state->pixels == NULL)
		return ASTER_ERROR_CALLBACK;
	surface_clear(context, aster_rgb(0, 0, 0));
	if (img_camera(context, 0.0, 0.0, 1.0) != ASTER_OK)
		return ASTER_ERROR_CALLBACK;

	expected_red = color_srgb8_to_linear(aster_rgb(255, 0, 0));
	expected_blue = color_srgb8_to_linear(aster_rgb(0, 0, 255));
	img_line(context,
		 aster_vec2(-12.0, -10.0),
		 aster_vec2(12.0, -10.0),
		 aster_rgb(255, 0, 0),
		 1);
	img_triangle(context,
		     aster_rgb(0, 0, 255),
		     aster_vec2(-5.0, 2.0),
		     aster_vec2(5.0, 2.0),
		     aster_vec2(0.0, 12.0));
	img_line(context,
		 aster_vec2(-DBL_MAX, 20.0),
		 aster_vec2(DBL_MAX, 20.0),
		 aster_rgb(255, 255, 255),
		 1);

	pixel_count = state->width * ASTER_RENDER_SCALE * state->height *
		      ASTER_RENDER_SCALE;
	for (size_t i = 0u; i < pixel_count; ++i) {
		const float *pixel = state->pixels[i];
		if (fabsf(pixel[0] - expected_red.r) < 0.001f &&
		    fabsf(pixel[1] - expected_red.g) < 0.001f &&
		    fabsf(pixel[2] - expected_red.b) < 0.001f)
			++red_pixels;
		if (fabsf(pixel[0] - expected_blue.r) < 0.001f &&
		    fabsf(pixel[1] - expected_blue.g) < 0.001f &&
		    fabsf(pixel[2] - expected_blue.b) < 0.001f)
			++blue_pixels;
		if (pixel[0] > 0.0f || pixel[1] > 0.0f || pixel[2] > 0.0f)
			++lit_pixels;
		if (pixel[0] > 0.99f && pixel[1] > 0.99f && pixel[2] > 0.99f)
			++white_pixels;
	}
	return red_pixels > 0u && blue_pixels > 0u && lit_pixels > 0u &&
			       white_pixels > 0u
		       ? ASTER_OK
		       : ASTER_ERROR_CALLBACK;
}

static void
test_2d_primitives(void)
{
	AsterConfig config = aster_config_make(64u, 48u, 1, 1.0);
	config.frame_count = 1;
	assert(aster_render(&config, calculate_2d_primitives, NULL) ==
	       ASTER_OK);
}

static void
test_radial_rendering(void)
{
	AsterConfig config = aster_default_config();
	config.width = 32u;
	config.height = 32u;
	config.frame_count = 1u;
	config.clear = aster_rgb(17, 23, 31);
	assert(aster_render(&config, calculate_radial_equivalence, NULL) ==
	       ASTER_OK);
}
static void
test_polygon_coverage(void)
{
	AsterConfig config = aster_default_config();
	config.width = 32u;
	config.height = 32u;
	config.frame_count = 1u;
	config.clear = aster_rgb(0, 0, 0);
	assert(aster_render(&config, calculate_polygon_coverage, NULL) ==
	       ASTER_OK);
	assert(aster_render(&config, calculate_invalid_raster_inputs, NULL) ==
	       ASTER_OK);
}
int
main(void)
{
	test_math();
	test_raster_span_bounds();
	test_extreme_line_clip();
	test_duration_limits();
	test_radial_rendering();
	test_polygon_coverage();
	test_context();
	test_renderer();
	test_2d_primitives();
	test_triangle_shared_edge();
	return 0;
}
