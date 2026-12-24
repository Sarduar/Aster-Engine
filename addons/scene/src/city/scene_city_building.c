#include "scene_internal.h"

/* A small architectural vocabulary for the procedural skyline.  The scene is
 * intentionally built from the engine's own projected polygons and lines so
 * it remains a zero-dependency Aster addon. */
static void
building_quad(SceneRuntime *runtime,
	      double x0,
	      double x1,
	      double y0,
	      double y1,
	      double z,
	      AsterColor color,
	      double t)
{
	SceneWorldPoint q[4] = {
		{x0, y0, z}, {x1, y0, z}, {x1, y1, z}, {x0, y1, z}};
	scene_poly_projected(runtime, q, 4, color, 1, 1, t);
}

static void
building_roof_unit(SceneRuntime *runtime,
		   double x,
		   double z,
		   double w,
		   double d,
		   double y,
		   double h,
		   int id,
		   double t)
{
	SceneWorldPoint front[4] = {
		{x, y, z}, {x + w, y, z}, {x + w, y + h, z}, {x, y + h, z}};
	SceneWorldPoint side[4] = {{x + w, y, z},
				   {x + w, y, z + d},
				   {x + w, y + h, z + d},
				   {x + w, y + h, z}};
	SceneWorldPoint top[4] = {{x, y + h, z},
				  {x + w, y + h, z},
				  {x + w, y + h, z + d},
				  {x, y + h, z + d}};
	AsterColor body = (id % 2) ? C(10, 18, 34) : C(14, 21, 38);
	scene_poly_projected(runtime, side, 4, C(6, 12, 26), 1, 1, t);
	scene_poly_projected(runtime, front, 4, body, 1, 1, t);
	scene_poly_projected(runtime, top, 4, C(27, 35, 51), 1, 1, t);
	scene_line3(runtime,
		    (SceneWorldPoint){x + 3, y + h, z - .2},
		    (SceneWorldPoint){x + w - 3, y + h, z - .2},
		    addon_fade(C(79, 99, 126), .48),
		    1,
		    t);
}

static void
building_draw_windows(SceneRuntime *runtime,
		      double x,
		      double z,
		      double w,
		      double h,
			      double floor_h,
		      int id,
		      int style,
		      double t)
{
	AddonBuildingStyle layout = addon_building_style(style);
	int rows = (int)(h / floor_h);
	int bays = (int)(w / layout.bay_width);
	double margin, bay_w, ww, wh;

	if (rows < 2)
		return;
	if (rows > 14)
		rows = 14;
	if (bays < 2)
		bays = 2;
	if (bays > 11)
		bays = 11;
	margin = fmax(5.0, w * .055);
	bay_w = (w - margin * 2.0) / bays;
	ww = bay_w * layout.window_width;
	wh = floor_h * layout.window_height;

	for (int row = 0; row < rows; row++) {
		double y = 9.0 + row * floor_h;
		if (y + wh > h - 8.0)
			continue;
		for (int col = 0; col < bays; col++) {
			double wx =
				x + margin + col * bay_w + (bay_w - ww) * .5;
			double wy = y + (floor_h - wh) * .5;
			double seed = addon_noise(id * 31 + row * 13 + col * 7,
						  91 + style * 13);
			double warm =
				addon_noise(id * 17 + row * 5 + col * 19, 117);
			int lit = addon_window_is_lit(&layout, style, row, col, id, seed);
			AsterColor glass;
			glass = lit
				? (warm > layout.warm_threshold
				   ? A(255, 207, 151, 148)
				   : A(151, 203, 237, 124))
				: A(7, 18, 34, 238);
			if (style != 0 && style != 3)
				glass = lit
					? (warm > layout.warm_threshold
					   ? A(255, 189, 128, 140)
					   : A(132, 177, 211, 118))
					: A(8, 16, 29, 242);
			building_quad(runtime,
				      wx - 1.5,
				      wx + ww + 1.5,
				      wy - 1.5,
				      wy + wh + 1.5,
				      z - .65,
				      C(27, 39, 58),
				      t);
			building_quad(runtime,
				      wx,
				      wx + ww,
				      wy,
				      wy + wh,
				      z - .9,
				      glass,
				      t);

			if (style == 1 && row < rows - 1 && seed > .25) {
				/* Residential balconies: a shallow slab and two
				 * tiny rails. */
				SceneWorldPoint rail_a = {
					wx - 1.0, wy - 1.0, z - 1.7};
				SceneWorldPoint rail_b = {
					wx + ww + 1.0, wy - 1.0, z - 1.7};
				SceneWorldPoint rail_c = {
					wx + ww + 1.0, wy + 1.4, z - 1.7};
				SceneWorldPoint rail_d = {
					wx - 1.0, wy + 1.4, z - 1.7};
				scene_line3(runtime,
					    rail_a,
					    rail_b,
					    addon_fade(C(91, 111, 134), .42),
					    1,
					    t);
				scene_line3(runtime,
					    rail_b,
					    rail_c,
					    addon_fade(C(91, 111, 134), .38),
					    1,
					    t);
				scene_line3(runtime,
					    rail_c,
					    rail_d,
					    addon_fade(C(91, 111, 134), .38),
					    1,
					    t);
			}
		}
	}
}

static void
building_draw_side_windows(SceneRuntime *runtime,
			   double x,
			   double z,
			   double d,
			   double w,
			   double h,
			   double floor_h,
			   int id,
			   double t)
{
	int rows = (int)(h / floor_h);
	int bays = (int)(d / 24.0);
	double bay_d, ww;
	if (rows > 12)
		rows = 12;
	if (bays < 1)
		bays = 1;
	if (bays > 5)
		bays = 5;
	bay_d = d / bays;
	ww = bay_d * .54;
	for (int row = 0; row < rows; row++) {
		double y = 10 + row * floor_h + floor_h * .22;
		for (int col = 0; col < bays; col++) {
			double q0 = (col + .5) * bay_d - ww * .5;
			double q1 = q0 + ww;
			double z0 = z + q0, z1 = z + q1;
			double x0 = x + w + q0 * .42, x1 = x + w + q1 * .42;
			double n =
				addon_noise(id * 23 + row * 9 + col * 11, 141);
			AsterColor c = n > .60 ? A(219, 170, 116, 136)
					       : A(8, 16, 29, 228);
			SceneWorldPoint q[4] = {{x0, y, z0},
						{x1, y, z1},
						{x1, y + floor_h * .50, z1},
						{x0, y + floor_h * .50, z0}};
			scene_poly_projected(
				runtime, q, 4, C(23, 35, 52), 1, 1, t);
			for (int vertex = 0; vertex < 4; ++vertex) {
				q[vertex].x += .45;
				q[vertex].z += .45;
			}
			scene_poly_projected(runtime, q, 4, c, 1, 1, t);
		}
	}
}

void
scene_draw_building(SceneRuntime *runtime,
		    double x,
		    double z,
		    double w,
		    double h,
		    int id,
		    double t)
{
	double d, floor_h, roof_y, trim, top_inset;
	int style;
	AddonBuildingStyle layout;
	SceneWorldPoint front[4], right[4], top[4];
	AsterColor fc, rc, roof;
	SceneScreenPoint screen;

	if (!isfinite(x) || !isfinite(z) || !isfinite(w) || !isfinite(h) ||
	    w < 20.0 || h < 28.0)
		return;
	style = (id % 5 + 5) % 5;
	layout = addon_building_style(style);
	d = fmax(14.0, 18.0 + addon_noise(id, 61) * 55.0);
	floor_h = layout.floor_height + addon_noise(id, 62) * 3.5;
	roof_y = h;
	trim = fmax(3.0, floor_h * .16);
	top_inset = (style == 0	  ? .045
		     : style == 1 ? .105
		     : style == 2 ? .025
		     : style == 3 ? .17
				  : .075) *
		    w;
	fc = style == 0	  ? C(9, 19, 35)
	     : style == 1 ? C(15, 20, 34)
	     : style == 2 ? C(17, 22, 37)
	     : style == 3 ? C(10, 16, 31)
			  : C(13, 20, 34);
	rc = style == 0 ? C(5, 12, 25) : C(7, 12, 25);
	roof = style == 2 ? C(31, 35, 48) : C(23, 31, 47);

	front[0] = (SceneWorldPoint){x, 0, z};
	front[1] = (SceneWorldPoint){x + w, 0, z};
	front[2] = (SceneWorldPoint){x + w - top_inset, roof_y, z};
	front[3] = (SceneWorldPoint){x + top_inset, roof_y, z};
	right[0] = (SceneWorldPoint){x + w, 0, z};
	right[1] = (SceneWorldPoint){x + w + d, 0, z + d};
	right[2] =
		(SceneWorldPoint){x + w + d - top_inset * .55, h * .96, z + d};
	right[3] = (SceneWorldPoint){x + w - top_inset, roof_y, z};
	top[0] = (SceneWorldPoint){x + top_inset, roof_y, z};
	top[1] = (SceneWorldPoint){x + w - top_inset, roof_y, z};
	top[2] = (SceneWorldPoint){x + w + d - top_inset * .55, h * .96, z + d};
	top[3] = (SceneWorldPoint){x + top_inset * .45, h * .96, z + d};

	scene_poly_projected(runtime, right, 4, rc, 1, 1, t);
	scene_poly_projected(runtime, front, 4, fc, 1, 1, t);
	scene_poly_projected(runtime, top, 4, roof, 1, 1, t);

	screen = scene_project(runtime, x + w * .5, h * .5, z, t);
	if (screen.s > .17) {
		/* Fine slab lines give the façade a readable floor rhythm. */
		for (int row = 1; row < (int)(h / floor_h); row++) {
			double yy = row * floor_h;
			if (yy >= h - 10)
				break;
			scene_line3(runtime,
				    (SceneWorldPoint){x + 2, yy, z - .8},
				    (SceneWorldPoint){x + w - 2, yy, z - .8},
				    addon_fade(C(61, 77, 101),
					       style == 0 ? .22 : .30),
				    1,
				    t);
		}
		/* Main façade windows are grouped into bays, not a flat
		 * checkerboard. */
		building_draw_windows(runtime,
				      x + top_inset * .42,
				      z,
				      w - top_inset * .84,
				      h - trim,
				      floor_h,
				      id,
				      style,
				      t);
		building_draw_side_windows(
			runtime, x, z, d, w, h, floor_h, id, t);

		/* Stronger vertical piers on masonry and residential façades.
		 */
		if (style != 0) {
			int piers = (int)(w / 48.0);
			if (piers > 1 && piers < 8) {
				for (int col = 1; col < piers; col++) {
					double xx = x + (double)col * w / piers;
					scene_line3(
						runtime,
						(SceneWorldPoint){
							xx, 5, z - 1.0},
						(SceneWorldPoint){
							xx - top_inset * .35,
							h - 4,
							z - 1.0},
						addon_fade(C(70, 86, 109), .26),
						1,
						t);
				}
			}
		}

		/* A denser, brighter podium makes the ground floor read as
		 * shops or a lobby. */
		if (h > 150.0) {
			double pod_h = fmin(h * .17, floor_h * 1.55);
			int panes = (int)(w / 18.0);
			if (panes > 10)
				panes = 10;
			if (panes < 2)
				panes = 2;
			for (int col = 0; col < panes; col++) {
				double pane_w = (w - 12.0) / panes;
				double px = x + 6.0 + col * pane_w;
				double variation =
					addon_noise(id * 19 + col * 7, 181);
				building_quad(runtime,
					      px + 1.5,
					      px + pane_w - 1.5,
					      5.0,
					      pod_h,
					      z - 1.15,
					      C(7, 18, 32),
					      t);
				if (variation > (style == 2 ? .48 : .69)) {
					AsterColor c =
						variation > .84
							? A(255, 194, 133, 144)
							: A(111, 170, 211, 106);
					building_quad(runtime,
						      px + 3.0,
						      px + pane_w - 3.0,
						      8.0,
						      pod_h - 3.0,
						      z - 1.35,
						      c,
						      t);
				}
			}
			scene_line3(
				runtime,
				(SceneWorldPoint){x + 2, pod_h + 3, z - 1.4},
				(SceneWorldPoint){
					x + w - 2, pod_h + 3, z - 1.4},
				addon_fade(C(105, 126, 151), .52),
				1,
				t);
		}

		/* A restrained crown vocabulary: mechanical penthouses, stepped
		 * caps, antennas and rooftop water tanks break the repeated
		 * flat roofline. */
		if (style == 0) {
			building_roof_unit(runtime,
					   x + w * .24,
					   z + d * .12,
					   w * .48,
					   d * .58,
					   h,
					   h * .095,
					   id,
					   t);
			building_roof_unit(runtime,
					   x + w * .72,
					   z + d * .20,
					   w * .13,
					   d * .30,
					   h,
					   h * .045,
					   id + 3,
					   t);
			scene_line3(
				runtime,
				(SceneWorldPoint){
					x + w * .48, h + h * .095, z + d * .30},
				(SceneWorldPoint){
					x + w * .48, h + h * .16, z + d * .30},
				addon_fade(C(116, 143, 175), .56),
				1,
				t);
		} else if (style == 1) {
			building_roof_unit(runtime,
					   x + w * .14,
					   z + d * .12,
					   w * .24,
					   d * .48,
					   h,
					   h * .08,
					   id + 1,
					   t);
			building_roof_unit(runtime,
					   x + w * .59,
					   z + d * .18,
					   w * .23,
					   d * .42,
					   h,
					   h * .06,
					   id + 2,
					   t);
		} else if (style == 2) {
			SceneWorldPoint cap[5] = {
				{x + w * .06, h, z},
				{x + w * .94, h, z},
				{x + w * .94, h + trim * 1.8, z},
				{x + w * .50, h + trim * 3.0, z},
				{x + w * .06, h + trim * 1.8, z}};
			scene_poly_projected(
				runtime, cap, 5, C(30, 37, 54), 1, 1, t);
			building_roof_unit(runtime,
					   x + w * .39,
					   z + d * .2,
					   w * .22,
					   d * .35,
					   h + trim * 1.8,
					   h * .055,
					   id + 4,
					   t);
		} else if (style == 3) {
			building_roof_unit(runtime,
					   x + w * .26,
					   z + d * .15,
					   w * .48,
					   d * .55,
					   h,
					   h * .11,
					   id + 5,
					   t);
			building_roof_unit(runtime,
					   x + w * .38,
					   z + d * .20,
					   w * .24,
					   d * .42,
					   h + h * .11,
					   h * .07,
					   id + 6,
					   t);
			scene_line3(
				runtime,
				(SceneWorldPoint){
					x + w * .50, h + h * .18, z + d * .36},
				(SceneWorldPoint){
					x + w * .50, h + h * .27, z + d * .36},
				addon_fade(C(130, 151, 178), .65),
				1,
				t);
		} else {
			for (int unit = 0; unit < 3; unit++) {
				double ux = x + w * (.16 + unit * .25);
				building_roof_unit(
					runtime,
					ux,
					z + d * .16,
					w * .15,
					d * .36,
					h,
					h * (.035 + .012 * (unit % 2)),
					id + unit,
					t);
			}
		}

		/* Cornice and two edge highlights add scale without outlining
		 * every edge. */
		scene_line3(runtime,
			    (SceneWorldPoint){x + 2, h - 2, z - 1.2},
			    (SceneWorldPoint){x + w - 2, h - 2, z - 1.2},
			    addon_fade(C(100, 120, 146), .42),
			    1,
			    t);
		scene_line3(runtime,
			    (SceneWorldPoint){x + 2, 12, z - 1.1},
			    (SceneWorldPoint){x + 2, h - 5, z - 1.1},
			    addon_fade(C(67, 86, 112), .32),
			    1,
			    t);
	}
}
