#include "scene_internal.h"

static void
landmark_face(SceneRuntime *runtime,
	      double x,
	      double z,
	      double w,
	      double d,
	      double y0,
	      double y1,
	      int style,
	      int id,
	      double t)
{
	SceneWorldPoint front[4] = {
		{x, y0, z}, {x + w, y0, z}, {x + w, y1, z}, {x, y1, z}};
	SceneWorldPoint side[4] = {{x + w, y0, z},
				   {x + w + d, y0, z + d},
				   {x + w + d, y1, z + d},
				   {x + w, y1, z}};
	SceneWorldPoint roof[4] = {{x, y1, z},
				   {x + w, y1, z},
				   {x + w + d, y1, z + d},
				   {x, y1, z + d}};
	AsterColor front_color = style == 0   ? C(10, 24, 42)
				 : style == 1 ? C(22, 25, 39)
					      : C(16, 25, 39);
	AsterColor side_color = style == 0 ? C(5, 13, 27) : C(8, 13, 26);
	int rows = (int)((y1 - y0) / (style == 1 ? 28.0 : 34.0));
	int cols = (int)(w / (style == 0 ? 31.0 : 28.0));
	double bay, ww, wh, floor_h;

	if (rows < 1)
		rows = 1;
	if (rows > 16)
		rows = 16;
	if (cols < 2)
		cols = 2;
	if (cols > 13)
		cols = 13;
	floor_h = (y1 - y0) / (rows + 1.0);
	bay = w / cols;
	ww = bay * (style == 0 ? .72 : style == 1 ? .44 : .57);
	wh = floor_h * (style == 0 ? .78 : style == 1 ? .62 : .56);

	scene_poly_projected(runtime, side, 4, side_color, 1, 1, t);
	scene_poly_projected(runtime, front, 4, front_color, 1, 1, t);
	scene_poly_projected(runtime, roof, 4, C(35, 45, 61), 1, 1, t);

	for (int row = 0; row < rows; row++) {
		double wy = y0 + floor_h * (row + .53) - wh * .5;
		for (int col = 0; col < cols; col++) {
			double shape =
				addon_noise(id * 29 + row * 7 + col * 31, 271);
			double wx0 = x + bay * col + (bay - ww) * .5;
			double wx = wx0 + (shape - .5) * bay * .10;
			double ww_i = ww * (.86 + shape * .23);
			double wh_i = wh * (.88 + (1.0 - shape) * .20);
			double n = addon_noise(id * 37 + row * 11 + col * 17,
					       203 + style * 19);
			double warmth =
				addon_noise(id * 13 + row * 23 + col * 5, 247);
			int lit = n > (style == 0   ? .79
				       : style == 1 ? .72
						    : .75);
			AsterColor glass;
			if (style == 0) {
				glass = lit ? (warmth > .62
						       ? A(255, 211, 159, 188)
						       : A(123, 198, 235, 166))
					    : A(8, 24, 42, 238);
			} else if (style == 1) {
				glass = lit ? (warmth > .48
						       ? A(255, 198, 132, 180)
						       : A(150, 185, 219, 146))
					    : A(11, 19, 33, 239);
			} else {
				glass = lit ? (warmth > .58
						       ? A(248, 199, 139, 164)
						       : A(117, 177, 212, 148))
					    : A(8, 17, 30, 241);
			}
			SceneWorldPoint frame[4] = {
				{wx - .9, wy - .9, z - .8},
				{wx + ww_i + .9, wy - .9, z - .8},
				{wx + ww_i + .9, wy + wh_i + .9, z - .8},
				{wx - .9, wy + wh_i + .9, z - .8}};
			SceneWorldPoint pane[4] = {
				{wx, wy, z - 1.0},
				{wx + ww_i, wy, z - 1.0},
				{wx + ww_i, wy + wh_i, z - 1.0},
				{wx, wy + wh_i, z - 1.0}};
			scene_poly_projected(
				runtime, frame, 4, C(35, 48, 66), 1, 1, t);
			scene_poly_projected(runtime, pane, 4, glass, 1, 1, t);
			if (style == 1 && row % 2 == 0) {
				scene_line3(runtime,
					    (SceneWorldPoint){
						    wx - 2, wy - 2, z - 1.6},
					    (SceneWorldPoint){wx + ww + 2,
							      wy - 2,
							      z - 1.6},
					    addon_fade(C(112, 126, 147), .42),
					    1,
					    t);
			}
		}
	}

	/* Architectural bays and spandrels break the repeated-window texture.
	 */
	if (style != 0) {
		int piers = cols > 5 ? 5 : cols - 1;
		for (int col = 1; col < piers; col++) {
			double xx = x + w * col / piers;
			scene_line3(runtime,
				    (SceneWorldPoint){xx, y0 + 3, z - 1.4},
				    (SceneWorldPoint){xx, y1 - 3, z - 1.4},
				    addon_fade(C(92, 105, 125),
					       style == 1 ? .48 : .34),
				    2,
				    t);
		}
	}
	scene_line3(runtime,
		    (SceneWorldPoint){x + 2, y1 - 2, z - 1.7},
		    (SceneWorldPoint){x + w - 2, y1 - 2, z - 1.7},
		    addon_fade(C(121, 139, 162), .52),
		    2,
		    t);
}

static void
landmark_tower(SceneRuntime *runtime,
	       double x,
	       double z,
	       double w,
	       double d,
	       double h,
	       int style,
	       int id,
	       double t)
{
	double inset1 = w * (style == 0 ? .10 : style == 1 ? .13 : .07);
	double inset2 = w * (style == 0 ? .22 : style == 1 ? .27 : .18);
	double y1 = h * (style == 1 ? .56 : .63);
	double y2 = h * (style == 0 ? .84 : .86);

	landmark_face(runtime, x, z, w, d, 0, y1, style, id, t);
	landmark_face(runtime,
		      x + inset1,
		      z + d * .10,
		      w - inset1 * 2.0,
		      d * .82,
		      y1,
		      y2,
		      style,
		      id + 1,
		      t);
	landmark_face(runtime,
		      x + inset2,
		      z + d * .18,
		      w - inset2 * 2.0,
		      d * .64,
		      y2,
		      h,
		      style,
		      id + 2,
		      t);

	if (style == 0) {
		/* Glass crown and a slim illuminated mast. */
		scene_line3(runtime,
			    (SceneWorldPoint){x + w * .50, h, z + d * .48},
			    (SceneWorldPoint){
				    x + w * .50, h + h * .20, z + d * .48},
			    addon_fade(C(150, 182, 213), .78),
			    2,
			    t);
		scene_line3(runtime,
			    (SceneWorldPoint){
				    x + w * .50 - 12, h + h * .10, z + d * .48},
			    (SceneWorldPoint){
				    x + w * .50 + 12, h + h * .10, z + d * .48},
			    addon_fade(C(125, 159, 193), .5),
			    1,
			    t);
	} else if (style == 1) {
		/* Art-deco crown with a stepped cap and antenna. */
		SceneWorldPoint cap[6] = {
			{x + inset2 - 5, h, z},
			{x + w - inset2 + 5, h, z},
			{x + w * .70, h + h * .035, z + d * .30},
			{x + w * .64, h + h * .070, z + d * .34},
			{x + w * .36, h + h * .070, z + d * .34},
			{x + w * .30, h + h * .035, z + d * .30}};
		scene_poly_projected(runtime, cap, 6, C(38, 43, 57), 1, 1, t);
		scene_line3(runtime,
			    (SceneWorldPoint){
				    x + w * .50, h + h * .08, z + d * .34},
			    (SceneWorldPoint){
				    x + w * .50, h + h * .20, z + d * .34},
			    addon_fade(C(165, 171, 184), .7),
			    2,
			    t);
	} else {
		/* Rooftop plant: visible housings, exhaust stacks and a water
		 * tank. */
		double rw = w * .18;
		SceneWorldPoint plant[4] = {
			{x + w * .16, h, z + d * .12},
			{x + w * .16 + rw, h, z + d * .12},
			{x + w * .16 + rw, h + h * .055, z + d * .44},
			{x + w * .16, h + h * .055, z + d * .44}};
		scene_poly_projected(runtime, plant, 4, C(27, 37, 51), 1, 1, t);
		scene_line3(runtime,
			    (SceneWorldPoint){x + w * .73, h, z + d * .18},
			    (SceneWorldPoint){
				    x + w * .73, h + h * .10, z + d * .18},
			    addon_fade(C(128, 145, 163), .65),
			    2,
			    t);
		scene_line3(runtime,
			    (SceneWorldPoint){
				    x + w * .73 - 7, h + h * .10, z + d * .18},
			    (SceneWorldPoint){
				    x + w * .73 + 7, h + h * .10, z + d * .18},
			    addon_fade(C(128, 145, 163), .56),
			    1,
			    t);
	}
}

static double
shore_random(unsigned int value, unsigned int salt)
{
	unsigned int x = value * 1664525u + salt * 1013904223u + 0x9e3779b9u;
	x ^= x >> 16;
	x *= 0x7feb352du;
	x ^= x >> 15;
	x *= 0x846ca68bu;
	x ^= x >> 16;
	return (double)(x & 0x00ffffffu) / 16777215.0;
}

static void
draw_lakeside_shore(SceneRuntime *runtime, double t)
{

	/* Nine uneven light clusters recede along the opposite shore. Each lamp
	   is projected from its own depth, so the line is not a flat 2D strip.
	 */
	for (int i = 0; i < 162; i++) {
		int group = i / 18;
		double center = -560.0 + group * 140.0;
		double z = 2600.0 + group * 185.0 +
			   shore_random((unsigned int)i, 612u) * 950.0;
		double screen_x =
			center +
			(shore_random((unsigned int)i, 613u) - .5) * 158.0;
		double scale = addon_camera_focal(scene_scene, t) /
			       (addon_camera_focal(scene_scene, t) + z);
		double x = screen_x / scale + addon_camera_pan(t) +
			   z * addon_camera_yaw(t);
		double h = 88.0 + sin(screen_x * .009 + group * .8) * 13.0 +
			   (shore_random((unsigned int)i, 614u) - .5) * 34.0;
		double intensity =
			.30 + .70 * shore_random((unsigned int)i, 616u);
		SceneScreenPoint lamp, reflection;
		AsterColor c;

		if (shore_random((unsigned int)i, 615u) < .24 ||
		    shore_random((unsigned int)group, 619u) < .07)
			continue;
		c = (i % 17 == 0)  ? A(174, 211, 255, 245)
		    : (i % 5 == 0) ? A(255, 225, 174, 248)
				   : A(255, 190, 119, 250);
		lamp = scene_project(runtime, x, h, z, t);
		img_glow(aster_vec2(lamp.x, lamp.y),
			 (7.0 + intensity * 6.0) * lamp.s,
			 addon_fade(c, (.16 + intensity * .22) * lamp.s));
		img_fillcircle(addon_fade(c, (.58 + intensity * .38) * lamp.s),
			       aster_vec2(lamp.x, lamp.y),
			       fmax(.72, (1.25 + intensity * 1.10) * lamp.s));

		/* A separate, weaker reflection is projected onto the lake
		 * plane. */
		if (i % 2 == 0) {
			double extent = 30.0 + 75.0 * lamp.s;
			double width = 2.5 + 7.0 * lamp.s;
			reflection = scene_project(runtime, x, 0.0, z, t);
			for (int k = 0; k < 11; k++) {
				double q = (k + .5) / 11.0;
				double envelope =
					.30 +
					.70 * sin(3.14159265358979323846 * q);
				double xx = reflection.x +
					    sin(t * .85 + i * .7 + k * .91) *
						    (1.0 + q * 3.2);
				double yy = reflection.y + 1.5 + q * extent;
				double segment =
					width * envelope *
					(.28 + .72 * (.5 + .5 * sin(i * 2.3 +
								    k * 1.91)));
				double alpha = (.075 + .11 * (1.0 - q)) *
					       intensity * lamp.s * envelope;
				if ((k + i) % 5 == 0)
					continue;
				img_line(
					aster_vec2(xx - segment * .5, yy),
					aster_vec2(xx + segment * .5, yy + .55),
					addon_fade(c, alpha),
					k < 3 ? 2 : 1);
			}
		}
	}
}

void
scene_draw_town(SceneRuntime *runtime, double t)
{

	if (scene_scene->city_band_count == 0) {
		draw_lakeside_shore(runtime, t);
		return;
	}

	for (size_t i = 0; i < scene_scene->city_band_count; i++) {
		scene_draw_city_band(runtime, &scene_scene->city_bands[i], t);
	}

	/* A few landmark silhouettes give the dense background a readable
	 * skyline. */
	landmark_tower(runtime, -1120, 1120, 320, 96, 520, 0, 701, t);
	landmark_tower(runtime, -180, 1010, 370, 108, 620, 1, 711, t);
	landmark_tower(runtime, 760, 1280, 340, 116, 465, 2, 721, t);

	for (size_t i = 0; i < 62; i++) {
		double x = -5200 + i * 170.0,
		       z = 3300 + addon_noise((int)i, 26) * 3100;
		double h = 80 + addon_noise((int)i, 27) * 360;
		if (addon_noise((int)i, 28) > .35) {
			SceneScreenPoint p = scene_project(runtime, x, h, z, t);
			img_glow(aster_vec2(p.x, p.y),
				 3.8 * p.s,
				 A(255, 174, 105, 56));
			img_fillcircle(A(255, 193, 130, 115),
				       aster_vec2(p.x, p.y),
				       fmax(.55, 1.2 * p.s));
		}
	}
}
