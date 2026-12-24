#ifndef ASTER_CONTEXT_INTERNAL_H
#define ASTER_CONTEXT_INTERNAL_H

#include "aster.h"
#include "image/image_internal.h"
#include "render/render_internal.h"
#include <stdbool.h>
#include <stdint.h>

struct AsterContext {
	AsterSurfaceState surface;
	AsterImageState image;
	AsterRng rng;
	size_t render_width;
	size_t render_height;
};

static inline AsterSurfaceState *
aster_surface_state(AsterContext *context)
{
	return context != NULL ? &context->surface : NULL;
}

static inline AsterImageState *
aster_image_state(AsterContext *context)
{
	return context != NULL ? &context->image : NULL;
}

static inline size_t
aster_context_render_width(const AsterContext *context)
{
	return context != NULL ? context->render_width : 0u;
}

static inline size_t
aster_context_render_height(const AsterContext *context)
{
	return context != NULL ? context->render_height : 0u;
}

void aster_context_init(AsterContext *context,
			const AsterContextConfig *config);
void aster_context_cleanup(AsterContext *context);

#endif
