#include "scene_internal.h"

void
scene_draw_stars(SceneRuntime *runtime, double t)
{

	for (size_t i = 0; i < scene_scene->star_count; i++) {
		const AddonStar *star = &scene_scene->stars[i];
		double pulse =
			.45 + .55 * (.5 + .5 * sin(t * (star->pulse + .1) +
						   star->phase));
		SceneScreenPoint p =
			scene_project(runtime, star->x, star->y, star->z, t);
		double r = star->radius * (0.52 + 0.58 * pulse);

		if (r > .24) {
			AsterColor c =
				addon_fade(star->color, .35 + .65 * pulse);
			img_fillcircle(c, aster_vec2(p.x, p.y), r);
			if (pulse > .88 && r > .85) {
				img_line(aster_vec2(p.x - 2 * r, p.y),
					 aster_vec2(p.x + 2 * r, p.y),
					 addon_fade(c, .55),
					 1);
				img_line(aster_vec2(p.x, p.y - 2 * r),
					 aster_vec2(p.x, p.y + 2 * r),
					 addon_fade(c, .55),
					 1);
			}
		}
	}
}
