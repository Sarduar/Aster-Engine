#include "fireworks_internal.h"

static void
light_building(FireworksRuntime *runtime,
	       double x,
	       double z,
	       double w,
	       double h,
	       int id,
	       double t)
{
	int style = (id % 5 + 5) % 5;
	AddonBuildingStyle layout = addon_building_style(style);
	double floor_h = layout.floor_height;
	int rows = (int)(h / floor_h);
	int cols = (int)(w / layout.bay_width);
	double margin, bay_w, ww, wh;
	ScreenPoint center;
	double center_energy;
	AsterColor center_color;
	double scale;

	if (rows < 2 || cols < 2)
		return;
	if (rows > 14)
		rows = 14;
	if (cols > 11)
		cols = 11;
	margin = fmax(5.0, w * .055);
	bay_w = (w - margin * 2.0) / cols;
	ww = bay_w * layout.window_width;
	wh = floor_h * layout.window_height;
	center = project(runtime, x + w * .5, h * .50, z, t);
	scale = center.s;

	center_energy =
		sample_lighting(runtime, x + w * .5, h * .52, z, &center_color);
	if (scale > .20 && center_energy > .22) {
		img_glow(aster_vec2(center.x, center.y),
			 (13 + center_energy * 17) * scale,
			 addon_fade(center_color, .035 * center_energy));
	}

	for (int row = 0; row < rows; row++) {
		double wy = 9.0 + row * floor_h + (floor_h - wh) * .5;
		if (wy + wh > h - 8.0)
			continue;
		if (scale < .17 && (row % 2) != 0)
			continue;
		for (int col = 0; col < cols; col++) {
			double wx =
				x + margin + col * bay_w + (bay_w - ww) * .5;
			double seed = addon_noise(id * 31 + row * 13 + col * 7,
					    91 + style * 13);
			double warm = addon_noise(id * 17 + row * 5 + col * 19, 117);
			double energy;
			ScreenPoint p;
			AsterColor c;
			int lit = addon_window_is_lit(&layout, style, row, col, id, seed);
			if (!lit || (scale < .17 && (col % 2) != 0))
				continue;
			energy = sample_lighting(runtime,
						 wx + ww * .5,
						 wy + wh * .5,
						 z - .9,
						 &c);
			if (energy < .14)
				continue;
			p = project(runtime,
				    wx + ww * .5,
				    wy + wh * .5,
				    z - 1.1,
				    t);
			c = aster_color_lerp(c,
				warm > .68 ? C(255, 225, 183)
					   : C(190, 218, 245),
				.12);
			img_glow(aster_vec2(p.x, p.y),
				 (2.0 + energy * 2.2) * p.s,
				 addon_fade(c, .06 + .16 * energy));
			img_fillcircle(addon_fade(c, .12 + .22 * energy),
				       aster_vec2(p.x, p.y),
				       fmax(.40, (.88 + energy * .58) * p.s));
		}
	}
}

static void
light_city_band(FireworksRuntime *runtime, const AddonCityBand *band, double t)
{
	for (int i = 0; i < band->count; i++) {
		AddonBuilding building = addon_city_building(band, i);
		light_building(runtime,
				building.x,
				building.z,
				building.width,
				building.height,
				band->id0 + i,
				t);
	}
}

void
draw_city_lighting(FireworksRuntime *runtime, double t)
{
	for (size_t i = 0; i < fw_scene->city_band_count; i++) {
		light_city_band(runtime, &fw_scene->city_bands[i], t);
	}
}
