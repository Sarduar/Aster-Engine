#include "scene_internal.h"

void
scene_draw_coastline(SceneRuntime *runtime, double t)
{
	SceneWorldPoint p[64];
	size_t ridge_count =
		scene_scene->ridges != NULL ? scene_scene->ridge_count : 0u;

	for (size_t i = 0; i < ridge_count; i++) {
		const AddonRidge *ridge = &scene_scene->ridges[i];
		if (ridge->z < 2000.0) {
			size_t n = ridge->point_count;
			if (n < 2 || ridge->points == NULL ||
			    n > sizeof(p) / sizeof(p[0]))
				continue;
			for (size_t j = 0; j < n; j++) {
				p[j].x = ridge->points[j].x;
				p[j].y = ridge->points[j].y;
				p[j].z = ridge->z;
			}
			scene_poly_projected(
				runtime, p, (int)n, ridge->fill, 1, 1, t);
		}
	}
}
