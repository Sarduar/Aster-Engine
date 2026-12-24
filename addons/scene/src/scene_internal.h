#ifndef SCENE_INTERNAL_H
#define SCENE_INTERNAL_H

#include "addon_shared.h"
#include "scene.h"
#include <math.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
	AsterContext *context;
	const AddonEnvironment *environment;
} SceneRuntime;

#define scene_context (runtime->context)
#define scene_scene (runtime->environment)

#define img_camera(...) img_camera(scene_context, __VA_ARGS__)
#define img_clear(...) img_clear(scene_context, __VA_ARGS__)
#define img_gradient(...) img_gradient(scene_context, __VA_ARGS__)
#define img_radial(...) img_radial(scene_context, __VA_ARGS__)
#define img_line(...) img_line(scene_context, __VA_ARGS__)
#define img_glow(...) img_glow(scene_context, __VA_ARGS__)
#define img_fillcircle(...) img_fillcircle(scene_context, __VA_ARGS__)
#define img_polygon(...) img_polygon(scene_context, __VA_ARGS__)
#define img_fillrect(...) img_fillrect(scene_context, __VA_ARGS__)
#define img_bezier(...) img_bezier(scene_context, __VA_ARGS__)

#define C(r, g, b) aster_rgb((r), (g), (b))
#define A(r, g, b, a) aster_rgba((r), (g), (b), (a))

typedef AddonScreenPoint SceneScreenPoint;
typedef AddonWorldPoint SceneWorldPoint;

static inline SceneScreenPoint
scene_project(
	SceneRuntime *runtime, double x, double height, double z, double t)
{
	AddonScreenPoint point =
		addon_project(scene_scene, (AddonWorldPoint){x, height, z}, t);
	return point;
}

#define scene_line3(runtime, ...) \
	addon_line3((runtime)->context, (runtime)->environment, __VA_ARGS__)
#define scene_poly_projected(runtime, ...) \
	addon_poly_projected((runtime)->context, (runtime)->environment, __VA_ARGS__)

void scene_draw_background(SceneRuntime *runtime, double t);
void scene_draw_stars(SceneRuntime *runtime, double t);
void scene_draw_landforms(SceneRuntime *runtime, double t);
void scene_draw_building(SceneRuntime *runtime,
			 double x,
			 double z,
			 double w,
			 double h,
			 int id,
			 double t);
void scene_draw_city_band(SceneRuntime *runtime,
			  const AddonCityBand *band,
			  double t);
void scene_draw_town(SceneRuntime *runtime, double t);
void scene_draw_coastline(SceneRuntime *runtime, double t);
void scene_draw_water(SceneRuntime *runtime, double t);
void scene_draw_tree(SceneRuntime *runtime,
		     double x,
		     double z,
		     double height,
		     double width,
		     int id,
		     double t);
void scene_draw_foreground(SceneRuntime *runtime, double t);

#ifdef __cplusplus
}
#endif

#endif
