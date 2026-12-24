#ifndef ASTER_OUT_H
#define ASTER_OUT_H

#include "aster.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum { ASTER_OUTPUT_PPM = 0, ASTER_OUTPUT_GIF = 1 } AsterOutputFormat;

typedef struct {
	AsterOutputFormat format;
	const char *path;
	int fps;
} AsterOutputConfig;

typedef struct AsterOutput AsterOutput;

/* The output object copies config->path. It is reusable until finish. */
AsterOutputConfig
aster_output_config_make(AsterOutputFormat, const char *, int);
/* The _ex form distinguishes invalid configuration from allocation failure. */
AsterResult aster_output_create_ex(const AsterOutputConfig *,
				   size_t,
				   size_t,
				   AsterOutput **);
/* Frames must be packed RGB8 and match the dimensions passed to create. */
AsterResult aster_output_write(AsterOutput *, const AsterImageView *);
AsterResult aster_output_finish(AsterOutput *);
void aster_output_destroy(AsterOutput *);
AsterResult aster_output_frame_callback(const AsterImageView *, void *);

#ifdef __cplusplus
}
#endif

#endif
