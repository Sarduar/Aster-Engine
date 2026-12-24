#include "scene_internal.h"

void
scene_draw_city_band(SceneRuntime *runtime, const AddonCityBand *band, double t)
{
	for (int i = 0; i < band->count; i++) {
		AddonBuilding building = addon_city_building(band, i);
		scene_draw_building(runtime,
				    building.x,
				    building.z,
				    building.width,
				    building.height,
				    band->id0 + i,
				    t);
	}
}
