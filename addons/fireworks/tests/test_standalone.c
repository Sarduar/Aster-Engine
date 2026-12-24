#include "aster.h"
#include "fireworks.h"

#include "test_assert.h"

struct FireworksTestData {
	const AddonEnvironment *environment;
	const FireworksConfig *config;
};

static AsterResult
render_fireworks(AsterContext *context,
		 AsterFrame *frame,
		 double time,
		 void *userdata)
{
	const struct FireworksTestData *data =
		(const struct FireworksTestData *)userdata;
	(void)frame;
	return fireworks_render(context, time, data->environment, data->config);
}

int
main(void)
{
	AsterConfig config = aster_default_config();
	AddonEnvironment environment = {0};
	AddonCityBand city_band = {0};
	Firework firework = {0};
	FireworksConfig fireworks_config = {&firework, 1u, NULL, 0u};
	struct FireworksTestData test_data = {&environment, &fireworks_config};
	AsterContext *context = NULL;
	AsterContextConfig context_config = aster_context_default_config();

	city_band.count = 2;
	city_band.x0 = -24.0;
	city_band.dx = 32.0;
	city_band.x_noise = 3.0;
	city_band.z0 = 120.0;
	city_band.z_noise = 24.0;
	city_band.w0 = 44.0;
	city_band.w_noise = 6.0;
	city_band.h0 = 132.0;
	city_band.h_noise = 18.0;
	city_band.id0 = 7;
	environment.horizon = 16.0;
	environment.camera_height = 64.0;
	environment.focal = 320.0;
	environment.city_bands = &city_band;
	environment.city_band_count = 1u;

	firework.launch = 0.0;
	firework.flight = 1.0;
	firework.x = 0.0;
	firework.y = -48.0;
	firework.radius = 28.0;
	firework.life = 2.0;
	firework.depth = 820.0;
	firework.kind = FIREWORKS_KIND_CHRYSANTHEMUM;
	firework.count = 18;
	firework.hot = aster_rgb(255, 238, 190);
	firework.main = aster_rgb(255, 120, 65);
	firework.accent = aster_rgb(255, 220, 120);

	config.width = 48u;
	config.height = 32u;
	config.frame_count = 1u;

	assert(aster_render(&config, render_fireworks, &test_data) == ASTER_OK);
	assert(fireworks_render(NULL, 0.0, &environment, &fireworks_config) ==
	       ASTER_ERROR_ARGUMENT);
	assert(aster_context_create_ex(&context_config, &context) == ASTER_OK);
	assert(fireworks_render(context, 0.0, &environment, NULL) ==
	       ASTER_ERROR_ARGUMENT);
	aster_context_destroy(context);
	return 0;
}
