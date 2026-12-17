#pragma once

#include <dlib/def.h>
#include <dlib/math/math_def.h>
#include "graphics/render_types.h" 

#define RENDERER_CLIP_STACK_MAX_DEPTH 16

typedef struct RendererStats {
    u32 quads_submitted;    // reached redner_quad
    u32 quads_culled;       // rejected on the CPU (outside screen or clip)
    u32 draw_calls;
    u32 flushes_early;      // times the frame buffer filled up mid-frame
} RendererStats;

typedef enum RendererErr {
    REDNERER_ERR_NO_ERROR,
    REDNERER_ERR_ALREADY_INITIALIZED,
    REDNERER_ERR_NOT_INITIALIZED,
    REDNERER_ERR_SHADER_FAILED,       // authoring error in the shaders, see shader_get_info_log()
    REDNERER_ERR_COUNT
} RendererErr;

#define REDNERER_OK RENDERER_ERR_NO_ERROR

b8                renderer_init(u32 max_quads_per_batch);
void              renderer_shutdown(void);
b8                renderer_is_initialized(void);
void              renderer_begin_frame(u32 fb_width, u32 fb_height, f32 time_seconds);
void              renderer_end_frame(void);
void              renderer_push_clip(Rect clip);
void              renderer_pop_clip(void);
void              renderer_quad(const Quad* q);
RendererStats     renderer_stats(void);
RendererErr       renderer_last_error(void);
const char*       renderer_error_to_str(RendererErr err);
void              renderer_clear_error(void);

#define RENDERER_SUCCESS (renderer_last_error() == REDNERER_OK)
#define RENDERER_LAST_ERR_STR renderer_error_to_str(renderer_last_error())
