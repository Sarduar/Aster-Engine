#include "context/context_internal.h"
#include <stdlib.h>
#include <string.h>

AsterContextConfig
aster_context_default_config(void)
{
	return (AsterContextConfig){0u};
}

void
aster_context_init(AsterContext *context, const AsterContextConfig *config)
{
	memset(context, 0, sizeof(*context));
	context->rng = aster_rng_seed(config != NULL ? config->rng_seed : 0u);
}

void
aster_context_cleanup(AsterContext *context)
{
	if (context == NULL)
		return;
	surface_shutdown(context);
	image_shutdown(context);
	memset(context, 0, sizeof(*context));
}

void
aster_context_seed_rng(AsterContext *context, uint64_t seed)
{
	if (context != NULL)
		context->rng = aster_rng_seed(seed);
}

AsterResult
aster_context_random_u32(AsterContext *context, uint32_t *out_value)
{
	if (context == NULL || out_value == NULL)
		return ASTER_ERROR_ARGUMENT;
	return aster_rng_u32(&context->rng, out_value);
}

AsterResult
aster_context_random_double(AsterContext *context, double *out_value)
{
	if (context == NULL || out_value == NULL)
		return ASTER_ERROR_ARGUMENT;
	return aster_rng_double(&context->rng, out_value);
}

AsterResult
aster_context_create_ex(const AsterContextConfig *config,
			AsterContext **out_context)
{
	AsterContext *context;

	if (out_context == NULL)
		return ASTER_ERROR_ARGUMENT;
	*out_context = NULL;

	context = (AsterContext *)malloc(sizeof(*context));
	if (context == NULL)
		return ASTER_ERROR_MEMORY;

	aster_context_init(context, config);
	*out_context = context;
	return ASTER_OK;
}

void
aster_context_destroy(AsterContext *context)
{
	if (context == NULL)
		return;
	aster_context_cleanup(context);
	free(context);
}
