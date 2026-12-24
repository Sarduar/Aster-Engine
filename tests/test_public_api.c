#include "aster.h"
#include "test_assert.h"

static AsterResult
draw_public_api(AsterContext *context,
		AsterFrame *frame,
		double time_seconds,
		void *userdata)
{
	AsterParticle particle;
	(void)userdata;

	assert(aster_context_width(context) == 32u);
	assert(aster_context_height(context) == 24u);
	img_clear(context, aster_rgb(8, 12, 24));
	particle = aster_particle_make(
		time_seconds, 0.0, 10.0, 1.0, aster_rgba(255, 180, 80, 255));
	return aster_particle(frame, particle);
}

int
main(void)
{
	AsterContextConfig context_config = aster_context_default_config();
	AsterContext *context;
	AsterConfig render_config;

	context_config.rng_seed = 123u;
	context = NULL;
	assert(aster_context_create_ex(&context_config, &context) == ASTER_OK);
	assert(context != NULL);
	{
		double random_value = -1.0;
		assert(aster_context_random_double(context, &random_value) ==
		       ASTER_OK);
		assert(random_value >= 0.0 && random_value < 1.0);
	}
	aster_context_destroy(context);

	render_config = aster_config_make(32u, 24u, 10, 0.2);
	assert(aster_render(&render_config, draw_public_api, NULL) == ASTER_OK);
	return 0;
}
