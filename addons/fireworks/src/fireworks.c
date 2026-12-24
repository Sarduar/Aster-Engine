#include "fireworks_internal.h"

AsterResult
fireworks_render(AsterContext *context,
		 double time,
		 const AddonEnvironment *environment,
		 const FireworksConfig *config)
{
	if (context == NULL || environment == NULL || config == NULL ||
	    (config->fireworks_count != 0u && config->fireworks == NULL) ||
	    (config->lane_count != 0u && config->lanes == NULL)) {
		return ASTER_ERROR_ARGUMENT;
	}

	FireworksRuntime runtime = {0};
	runtime.context = context;
	runtime.environment = environment;
	runtime.config = config;
	fireworks_draw_fireworks(&runtime, time);
	return ASTER_OK;
}
