#ifndef FIREWORKS_INTERNAL_H
#define FIREWORKS_INTERNAL_H

#include "addon_shared.h"
#include "fireworks.h"
#include <math.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PI 3.14159265358979323846
#define C(r, g, b) aster_rgb((r), (g), (b))
#define A(r, g, b, a) aster_rgba((r), (g), (b), (a))

typedef AddonScreenPoint ScreenPoint;
typedef AddonWorldPoint WorldPoint;
typedef struct {
	double x, h, z, power, radius;
	AsterColor color;
} FireLight;

typedef struct {
	AsterContext *context;
	const AddonEnvironment *environment;
	const FireworksConfig *config;
	FireLight lights[32];
	int light_count;
	double frame_time;
} FireworksRuntime;

#define fw_context (runtime->context)
#define fw_scene (runtime->environment)
#define fw_fireworks (runtime->config->fireworks)
#define fw_firework_count (runtime->config->fireworks_count)
#define fire_lights (runtime->lights)
#define fire_light_count (runtime->light_count)
#define frame_time (runtime->frame_time)

#define img_camera(...) img_camera(fw_context, __VA_ARGS__)
#define img_clear(...) img_clear(fw_context, __VA_ARGS__)
#define img_gradient(...) img_gradient(fw_context, __VA_ARGS__)
#define img_radial(...) img_radial(fw_context, __VA_ARGS__)
#define img_line(...) img_line(fw_context, __VA_ARGS__)
#define img_glow(...) img_glow(fw_context, __VA_ARGS__)
#define img_fillcircle(...) img_fillcircle(fw_context, __VA_ARGS__)
#define img_polygon(...) img_polygon(fw_context, __VA_ARGS__)
#define img_fillrect(...) img_fillrect(fw_context, __VA_ARGS__)
#define img_bezier(...) img_bezier(fw_context, __VA_ARGS__)

static inline ScreenPoint
project(FireworksRuntime *runtime, double x, double height, double z, double t)
{
	AddonScreenPoint point =
		addon_project(fw_scene, (AddonWorldPoint){x, height, z}, t);
	return point;
}

#define line3(runtime, ...) \
	addon_line3((runtime)->context, (runtime)->environment, __VA_ARGS__)

static inline void
glow3(FireworksRuntime *runtime,
      double x,
      double h,
      double z,
      double r,
      AsterColor c,
      double t)
{
	ScreenPoint p = project(runtime, x, h, z, t);
	img_glow(aster_vec2(p.x, p.y), r * p.s, c);
}

#define poly_projected(runtime, ...) \
	addon_poly_projected((runtime)->context, (runtime)->environment, __VA_ARGS__)

static inline double
firework_depth(const Firework *f)
{
	int seed = (int)(f->launch * 100.0 + .5);
	if (f->depth > 0.0)
		return f->depth;
	return 80.0 + 5200.0 * pow(addon_noise(seed, 88), 1.12);
}

static inline double
firework_height(const Firework *f)
{
	return 410.0 + (-f->y - 100.0) * 1.55;
}

static inline double
firework_near_shadow(const Firework *f)
{
	double z = firework_depth(f);
	return addon_clamp01((2200.0 - z) / 2200.0);
}

static inline double
firework_x(FireworksRuntime *runtime, const Firework *f)
{
	double z = firework_depth(f);
	double x = f->x * (1.0 + z / fw_scene->focal);
	const double *lanes = runtime->config->lanes;
	size_t lane_count = runtime->config->lane_count;

	if (lanes == NULL || lane_count == 0)
		return x;
	if (lane_count == 1)
		return lanes[0];

	{
		double best = lanes[0], bestd = fabs(x - best);
		for (size_t i = 1; i < lane_count; i++) {
			double d = fabs(x - lanes[i]);
			if (d < bestd) {
				bestd = d;
				best = lanes[i];
			}
		}
		return best + 0.18 * (x - best);
	}
}

static inline double
sample_lighting(FireworksRuntime *runtime,
		double x,
		double h,
		double z,
		AsterColor *out)
{
	double rr = 0.0, gg = 0.0, bb = 0.0, total = 0.0;

	for (int i = 0; i < fire_light_count; i++) {
		const FireLight *l = &fire_lights[i];
		double dx = x - l->x, dy = (h - l->h) * .82,
		       dz = (z - l->z) * .68;
		double d2 = dx * dx + dy * dy + dz * dz, rad = l->radius;
		double w = l->power / (1.0 + d2 / (rad * rad));
		total += w;
		rr += l->color.r * w;
		gg += l->color.g * w;
		bb += l->color.b * w;
	}

	if (total > 1e-6) {
		out->r = (unsigned char)fmin(255.0, rr / total + .5);
		out->g = (unsigned char)fmin(255.0, gg / total + .5);
		out->b = (unsigned char)fmin(255.0, bb / total + .5);
		out->a = 255;
	} else {
		*out = aster_rgb(0, 0, 0);
	}
	return addon_clamp01(total * .92);
}

void draw_rocket(FireworksRuntime *runtime, const Firework *f, double t);
void draw_smoke(FireworksRuntime *runtime, const Firework *f, double age);
void draw_burst(FireworksRuntime *runtime, const Firework *f, double t);
void draw_reflected_burst_particles(FireworksRuntime *runtime,
				    const Firework *f,
				    double age,
				    double t);
void draw_reflection(FireworksRuntime *runtime, const Firework *f, double t);
void fireworks_draw_fireworks(FireworksRuntime *runtime, double t);
void draw_water_firelight(FireworksRuntime *runtime, double t);
void draw_city_lighting(FireworksRuntime *runtime, double t);

#ifdef __cplusplus
}
#endif

#endif
