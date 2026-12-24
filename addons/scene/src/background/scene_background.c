#include "scene_internal.h"

void
scene_draw_background(SceneRuntime *runtime, double t)
{

	if (!isfinite(t))
		t = 0;
	img_camera(0, 0, 1);
	img_clear(scene_scene->clear);
	img_gradient(-360,
		     scene_scene->horizon + 12,
		     scene_scene->clear,
		     scene_scene->sky_bottom);
	img_radial(aster_vec2(0, scene_scene->horizon - 36),
		   scene_scene->city_band_count == 0 ? 470 : 340,
		   addon_fade(scene_scene->sky_glow_inner,
			      scene_scene->city_band_count == 0 ? .30 : .15),
		   addon_fade(scene_scene->sky_glow_outer, .018));
	if (scene_scene->city_band_count == 0) {
		img_radial(aster_vec2(-430, scene_scene->horizon - 8),
			   280,
			   aster_rgba(42, 65, 102, 18),
			   aster_rgba(14, 24, 43, 0));
		img_radial(aster_vec2(390, scene_scene->horizon - 12),
			   320,
			   aster_rgba(38, 58, 92, 16),
			   aster_rgba(14, 24, 43, 0));
	}

	scene_draw_water(runtime, t);
	scene_draw_stars(runtime, t);
	scene_draw_landforms(runtime, t);
	scene_draw_town(runtime, t);
	scene_draw_coastline(runtime, t);

	/* The stylized horizon streaks belong to the city backdrop, not an open
	 * lake. */
	if (scene_scene->city_band_count > 0) {
		for (int i = 0; i < 7; i++) {
			double y = scene_scene->horizon + 4.5 + i * 1.05;
			img_line(aster_vec2(-920, y),
				 aster_vec2(920, y),
				 addon_fade(scene_scene->sky_top,
					    (30 - i * 3) / 255.0),
				 1);
		}
		img_line(aster_vec2(-980, scene_scene->horizon + 5),
			 aster_vec2(980, scene_scene->horizon + 5),
			 addon_fade(scene_scene->sky_top, 84 / 255.0),
			 2);
	}
}
