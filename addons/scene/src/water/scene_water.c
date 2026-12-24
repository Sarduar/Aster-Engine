#include "scene_internal.h"

static double
water_hash(int index, int salt)
{
	double value;
	value = sin((index + 1) * 127.1 + (salt + 1) * 311.7) * 43758.5453123;
	return value - floor(value);
}

static void
draw_water_plane(SceneRuntime *runtime, double time)
{
	double focal = addon_camera_focal(scene_scene, time);
	double near_scale = focal / (focal + 0.0);
	double far_depth = scene_scene->water_distance;
	double far_scale = focal / (focal + far_depth);
	SceneWorldPoint corners[4] = {{-790.0 / near_scale, 0.0, 0.0},
				      {790.0 / near_scale, 0.0, 0.0},
				      {790.0 / far_scale, 0.0, far_depth},
				      {-790.0 / far_scale, 0.0, far_depth}};

	scene_poly_projected(
		runtime, corners, 4, scene_scene->water_mid, 1, 1, time);
}

static void
draw_city_water_streaks(SceneRuntime *runtime, double time)
{
	double focal = addon_camera_focal(scene_scene, time);
	double pan = addon_camera_pan(time);
	double yaw = addon_camera_yaw(time);

	for (int i = 0; i < 380; i++) {
		double depth =
			80.0 + pow(addon_noise(i, 18), 1.65) *
				       (scene_scene->water_distance - 160.0);
		double scale = focal / (focal + depth);
		double screen_x = -635.0 + addon_noise(i, 14) * 1270.0;
		double world_x = screen_x / scale + pan + depth * yaw;
		double length = (12.0 + addon_noise(i, 44) * 128.0) *
				(0.30 + 0.70 * scale);
		double phase =
			time * (2.2 + addon_noise(i, 42) * 2.4) + i * 1.71;
		SceneWorldPoint start = {world_x, 0.0, depth};
		SceneWorldPoint end = {
			world_x + length / scale, 1.1 * sin(phase), depth};
		int alpha = (int)((24.0 + addon_noise(i, 45) * 58.0) *
				  (0.32 + 0.68 * scale));
		AsterColor color = i % 7 == 0
					   ? addon_fade(A(174, 203, 239, 188),
							alpha / 255.0)
					   : addon_fade(A(112, 145, 190, 164),
							alpha / 255.0);
		scene_line3(runtime, start, end, color, 1, time);
	}
}

static void
draw_city_water_ribbons(SceneRuntime *runtime, double time)
{
	for (int i = 0; i < 9; i++) {
		double base_x = -610.0 + i * 152.5;
		for (int segment = 0; segment < 13; segment++) {
			double depth0 =
				35.0 +
				segment * (scene_scene->water_distance / 13.0);
			double depth1 =
				35.0 +
				(segment + 1) *
					(scene_scene->water_distance / 13.0);
			double x0 = base_x +
				    sin(time * 0.7 + segment * 0.8 + i) * 7.0;
			double x1 =
				base_x +
				sin(time * 0.7 + (segment + 1) * 0.8 + i) * 7.0;
			if (addon_noise(i * 31 + segment, 77) > 0.28) {
				SceneWorldPoint start = {x0, 0.0, depth0};
				SceneWorldPoint end = {x1, 0.0, depth1};
				AsterColor color =
					addon_fade(scene_scene->sky_glow_inner,
						   0.10 + (i % 3) * 0.04);
				scene_line3(
					runtime, start, end, color, 1, time);
			}
		}
	}
}

static void
draw_city_water_shimmers(SceneRuntime *runtime, double time)
{
	double focal = addon_camera_focal(scene_scene, time);
	double pan = addon_camera_pan(time);
	double yaw = addon_camera_yaw(time);

	for (int i = 0; i < 88; i++) {
		double depth = 40.0 + addon_noise(i, 91) * 1500.0;
		double scale = focal / (focal + depth);
		double screen_x = -620.0 + addon_noise(i, 92) * 1240.0;
		double world_x = screen_x / scale + pan + depth * yaw;
		double length = (18.0 + addon_noise(i, 93) * 72.0) * scale;
		SceneScreenPoint point =
			scene_project(runtime, world_x, 0.0, depth, time);
		AsterColor color =
			addon_fade(A(155, 190, 230, 150), 0.22 + 0.34 * scale);
		img_line(aster_vec2(point.x, point.y),
			 aster_vec2(point.x + length,
				    point.y + sin(time * 3.0 + i) * 0.7),
			 color,
			 1);
	}
}

static void
draw_city_water_wavelets(SceneRuntime *runtime, double time)
{
	for (int i = 0; i < 190; i++) {
		double depth = water_hash(i, 3);
		double y = 184.0 + depth * 170.0;
		double x = -635.0 + water_hash(i, 7) * 1270.0;
		double length = (5.0 + depth * 78.0) *
				(0.42 + water_hash(i, 11) * 0.82);
		double drift =
			sin(time * (1.0 + water_hash(i, 13) * 1.6) + i * 0.73) *
			(0.5 + depth * 2.4);
		int warm = i % 11 == 0;
		AsterColor color =
			warm ? A(255, 193, 133, 132) : A(149, 185, 225, 142);
		double alpha = warm ? 0.30 + depth * 0.25 : 0.28 + depth * 0.34;
		img_line(aster_vec2(x, y),
			 aster_vec2(x + length, y + drift),
			 addon_fade(color, alpha),
			 1);
	}
}

static void
draw_open_water_ripples(SceneRuntime *runtime, double time)
{
	double focal = addon_camera_focal(scene_scene, time);
	double pan = addon_camera_pan(time);
	double yaw = addon_camera_yaw(time);

	for (int i = 0; i < 260; i++) {
		double noise_value = addon_noise(i, 18);
		double depth =
			140.0 + pow(noise_value, 1.8) *
					(scene_scene->water_distance - 260.0);
		double scale = focal / (focal + depth);
		double screen_x = -635.0 + addon_noise(i, 14) * 1270.0;
		double world_x = screen_x / scale + pan + depth * yaw;
		double length = (7.0 + addon_noise(i, 44) * 72.0) *
				(0.26 + 0.74 * scale);
		double phase =
			time * (1.3 + addon_noise(i, 42) * 1.8) + i * 1.71;
		double wave = 0.38 * sin(phase) + 0.18 * sin(phase * 1.73 + i);
		SceneWorldPoint start = {world_x, 0.0, depth};
		SceneWorldPoint end = {
			world_x + length / scale, wave / scale, depth};
		int alpha = (int)((13.0 + addon_noise(i, 45) * 39.0) *
				  (0.22 + 0.78 * scale));
		AsterColor color = i % 13 == 0 ? A(178, 205, 238, 190)
					       : A(104, 139, 184, 170);
		scene_line3(runtime,
			    start,
			    end,
			    addon_fade(color, alpha / 255.0),
			    1,
			    time);
	}
}

static void
draw_open_water_wavelets(SceneRuntime *runtime, double time)
{
	for (int i = 0; i < 138; i++) {
		double depth = water_hash(i, 3);
		double y = 183.0 + depth * 170.0;
		double x = -635.0 + water_hash(i, 7) * 1270.0;
		double length = (4.0 + depth * 52.0) *
				(0.46 + water_hash(i, 11) * 0.75);
		double drift =
			sin(time * (1.0 + water_hash(i, 13) * 1.3) + i * 0.73) *
			(0.35 + depth * 1.7);
		int warm = i % 19 == 0;
		AsterColor color =
			warm ? A(255, 199, 150, 122) : A(143, 177, 218, 135);
		double alpha = warm ? 0.15 + depth * 0.18 : 0.12 + depth * 0.23;
		img_line(aster_vec2(x, y),
			 aster_vec2(x + length, y + drift),
			 addon_fade(color, alpha),
			 1);
	}
}

static void
draw_city_water(SceneRuntime *runtime, double time)
{
	draw_water_plane(runtime, time);
	draw_city_water_streaks(runtime, time);
	draw_city_water_ribbons(runtime, time);
	draw_city_water_shimmers(runtime, time);
	draw_city_water_wavelets(runtime, time);
}

static void
draw_open_water(SceneRuntime *runtime, double time)
{
	draw_water_plane(runtime, time);
	img_gradient((int)(scene_scene->horizon + 5.0),
		     360,
		     scene_scene->water_far,
		     scene_scene->water_near);
	draw_open_water_ripples(runtime, time);
	draw_open_water_wavelets(runtime, time);
}

void
scene_draw_water(SceneRuntime *runtime, double time)
{
	if (scene_scene->city_band_count > 0u) {
		draw_city_water(runtime, time);
		return;
	}
	draw_open_water(runtime, time);
}
