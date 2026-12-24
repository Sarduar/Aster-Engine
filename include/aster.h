#ifndef ASTER_H
#define ASTER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ASTER_MAX_PARTICLES 20000u

typedef enum {
	ASTER_OK = 0,
	ASTER_ERROR_ARGUMENT = -1,
	ASTER_ERROR_CONFIG = -2,
	ASTER_ERROR_MEMORY = -3,
	ASTER_ERROR_LIMIT = -4,
	ASTER_ERROR_IO = -5,
	ASTER_ERROR_CALLBACK = -6,
	ASTER_ERROR_STATE = -7
} AsterResult;

typedef struct {
	unsigned char r;
	unsigned char g;
	unsigned char b;
	unsigned char a;
} AsterColor;

typedef struct {
	double x;
	double y;
} AsterVec2;

typedef struct {
	double x;
	double y;
	double z;
	double size;
	double alpha;
	double glow;
	AsterColor color;
} AsterParticle;
typedef struct {
	int fps;
	int frame_count;
	unsigned start_frame;
	double focal;
	double camera_x;
	double camera_y;
	AsterColor clear;
	size_t width;
	size_t height;
	double duration_seconds;
} AsterConfig;

typedef struct AsterContext AsterContext;
typedef struct AsterFrame AsterFrame;

/* Context and Frame are borrowed and valid only during this callback
 * invocation. userdata remains owned by the caller and is never freed by Core.
 */
typedef AsterResult (*AsterCalculateFn)(AsterContext *,
					AsterFrame *,
					double,
					void *);

/* Read-only packed RGB8 frame, borrowed for the callback duration. */
typedef struct {
	const unsigned char *pixels;
	size_t width;
	size_t height;
	size_t stride;
	size_t frame_index;
	size_t frame_count;
	unsigned frame_number;
	double time;
	double duration;
} AsterImageView;

/* image and image->pixels are borrowed for this call; userdata remains
 * caller-owned. */
typedef AsterResult (*AsterFrameCallback)(const AsterImageView *, void *);

/* Math */
/* Clamp swaps reversed bounds; non-finite value input maps to the lower bound.
 */
double aster_clamp(double, double, double);
/* Checked interpolation functions write outputs only on success. */
AsterResult aster_lerp(double, double, double, double *out_value);
AsterResult aster_inverse_lerp(double, double, double, double *out_t);
AsterResult aster_smoothstep(double, double, double, double *out_value);
double aster_degrees_to_radians(double);

AsterVec2 aster_vec2(double x, double y);
AsterVec2 aster_vec2_add(AsterVec2, AsterVec2);
double aster_vec2_dot(AsterVec2, AsterVec2);
double aster_vec2_length(AsterVec2);
/* Normalise, project and reflect reject non-finite or zero direction vectors.
 * Output values are written only when the operation succeeds. */
AsterResult aster_vec2_normalize(AsterVec2, AsterVec2 *out_value);
AsterVec2 aster_vec2_rotate(AsterVec2, double);
AsterResult aster_vec2_project(AsterVec2, AsterVec2, AsterVec2 *out_value);
/* Bezier t may extrapolate outside [0, 1]. Overflow is reported, not clamped.
 */
AsterResult
aster_bezier2(AsterVec2, AsterVec2, AsterVec2, double, AsterVec2 *out_point);
AsterResult aster_bezier3(AsterVec2,
			  AsterVec2,
			  AsterVec2,
			  AsterVec2,
			  double,
			  AsterVec2 *out_point);

AsterColor aster_color_lerp(AsterColor, AsterColor, double);
AsterColor aster_rgb(int, int, int);
AsterColor aster_rgba(int, int, int, int);

typedef struct {
	uint64_t state;
} AsterRng;
AsterRng aster_rng_seed(uint64_t);
/* Random generators validate pointers; output values are written on success. */
AsterResult aster_rng_u32(AsterRng *, uint32_t *out_value);
AsterResult aster_rng_double(AsterRng *, double *out_value);
/* Reversed finite range endpoints are swapped. */
AsterResult aster_rng_range(AsterRng *, double, double, double *out_value);
/* Noise coordinates must be finite and within the signed 64-bit lattice range.
 */
AsterResult aster_noise1(double, uint64_t, double *out_value);
AsterResult aster_noise2(double, double, uint64_t, double *out_value);

/* Context */
typedef struct {
	uint64_t rng_seed;
} AsterContextConfig;

AsterContextConfig aster_context_default_config(void);
/* The _ex form reports allocation and argument errors explicitly. */
AsterResult aster_context_create_ex(const AsterContextConfig *config,
				    AsterContext **out_context);
void aster_context_destroy(AsterContext *);
void aster_context_seed_rng(AsterContext *, uint64_t);
AsterResult aster_context_random_u32(AsterContext *, uint32_t *out_value);
AsterResult aster_context_random_double(AsterContext *, double *out_value);

/* Renderer & Timeline Configuration API */
AsterConfig aster_default_config(void);
AsterConfig aster_config_make(size_t, size_t, int, double);
void aster_config_set_resolution(AsterConfig *, size_t, size_t);
void aster_config_set_fps(AsterConfig *, int);
void aster_config_set_duration(AsterConfig *, double);

size_t aster_context_width(const AsterContext *);
size_t aster_context_height(const AsterContext *);
typedef struct {
	double time;
	double duration;
	double progress;
	size_t index;
	size_t count;
} AsterFrameInfo;

/* Returns ASTER_ERROR_ARGUMENT for a NULL frame or output pointer. */
AsterResult aster_frame_get_info(const AsterFrame *, AsterFrameInfo *out_info);

AsterParticle aster_particle_make(double, double, double, double, AsterColor);
AsterResult aster_particle(AsterFrame *, AsterParticle);
/* Render without retaining or exporting frame pixels. */
AsterResult aster_render(const AsterConfig *, AsterCalculateFn, void *);
/* Deliver each completed frame to a consumer without requiring file output. */
AsterResult aster_render_frames(const AsterConfig *config,
				AsterCalculateFn calculate,
				void *calculate_userdata,
				AsterFrameCallback callback,
				void *callback_userdata);
const char *aster_result_string(AsterResult);

/* Drawing commands are non-allocating operations. Invalid primitive inputs or
 * an unavailable Surface are ignored; camera setup reports errors separately.
 */
AsterResult img_camera(AsterContext *, double, double, double);
void img_clear(AsterContext *, AsterColor);
void img_pixel(AsterContext *, int, int, AsterColor);
void img_line(AsterContext *context,
	      AsterVec2 start,
	      AsterVec2 end,
	      AsterColor color,
	      int width);
void img_rect(AsterContext *context,
	      AsterVec2 origin,
	      AsterVec2 size,
	      AsterColor color,
	      bool fill,
	      int width);
void img_ellipse(AsterContext *context,
		 AsterVec2 center,
		 AsterVec2 radii,
		 AsterColor color,
		 bool fill,
		 int width);
void img_fillcircle(AsterContext *context,
		    AsterColor color,
		    AsterVec2 center,
		    double radius);
void img_fillrect(AsterContext *context,
		  AsterColor color,
		  AsterVec2 origin,
		  AsterVec2 size);
void img_triangle(AsterContext *context,
		  AsterColor color,
		  AsterVec2 a,
		  AsterVec2 b,
		  AsterVec2 c);
void img_polygon(AsterContext *context,
		 const AsterVec2 *points,
		 int count,
		 AsterColor color,
		 bool fill,
		 int width);
void img_bezier(AsterContext *context,
		AsterVec2 a,
		AsterVec2 b,
		AsterVec2 c,
		AsterVec2 d,
		AsterColor color,
		int width);
void img_radial(AsterContext *context,
		AsterVec2 center,
		double radius,
		AsterColor center_color,
		AsterColor edge_color);
void img_gradient(AsterContext *context,
		  int y0,
		  int y1,
		  AsterColor start,
		  AsterColor end);
void img_glow(AsterContext *context,
	      AsterVec2 center,
	      double radius,
	      AsterColor color);

#ifdef __cplusplus
}
#endif

#endif
