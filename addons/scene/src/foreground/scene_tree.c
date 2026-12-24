#include "scene_internal.h"

void
scene_draw_tree(SceneRuntime *runtime,
		double x,
		double z,
		double height,
		double width,
		int id,
		double t)
{

	for (int i = 0; i < 6; i++) {
		double y0 = height * (.03 + i * .145),
		       y1 = height * (.36 + i * .115);
		double w = width * (.62 - i * .075),
		       cx = x + (addon_noise(id, i) - .5) * width * .08;
		SceneWorldPoint tier[5] = {
			{cx - w, y0, z},
			{cx - w * .58, y0 + height * .045, z + 7},
			{cx + width * .035, y1, z + 18},
			{cx + w * .76, y0 + height * .06, z + 9},
			{cx + w, y0, z}};
		scene_poly_projected(runtime,
				     tier,
				     5,
				     i % 2 ? C(4, 13, 23) : C(5, 18, 28),
				     1,
				     1,
				     t);
	}

	{
		SceneWorldPoint trunk[4] = {
			{x - width * .045, 0, z},
			{x + width * .045, 0, z},
			{x + width * .025, height * .22, z},
			{x - width * .025, height * .22, z}};
		scene_poly_projected(runtime, trunk, 4, C(10, 12, 18), 1, 1, t);
	}
}

void
scene_draw_foreground(SceneRuntime *runtime, double t)
{

	for (size_t i = 0; i < scene_scene->tree_count; i++) {
		scene_draw_tree(runtime,
				scene_scene->trees[i].x,
				scene_scene->trees[i].z,
				scene_scene->trees[i].h,
				scene_scene->trees[i].w,
				scene_scene->trees[i].id,
				t);
	}
}
