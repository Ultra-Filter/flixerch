#pragma once

#include <dlib/def.h>
#include <dlib/math/math_def.h>
#include "graphics/render_types.h"

#define QUAD_RENDER_FLAG_BG_GRAD_TYPE(grad)       ((((u32)(grad))  << 27) & 0xF8000000)
#define QUAD_RENDER_FLAG_BG_COLS_COUNT(count)     ((((u32)(count)) << 24) & 0x07000000)
#define QUAD_RENDER_FLAG_BORDER_GRAD_TYPE(grad)   ((((u32)(grad))  << 19) & 0x00F80000)
#define QUAD_RENDER_FLAG_BORDER_COLS_COUNT(count) ((((u32)(count)) << 16) & 0x00070000)
#define QUAD_RENDER_FLAG_HAS_TEXTURE(has_tex)     ((has_tex ? 1UL : 0UL)  << 15)

b8   quad_renderer_init(u32 max_quad_instances);
void quad_renderer_shutdown(void);
void quad_renderer_begin_frame(void);
u32 quad_renderer_upload(QuadInstance* instances, u32 instances_count);
void quad_renderer_draw(u32 first, u32 count, Texture texture);

void quad_instance_make(const Quad* quad, Rect clip, QuadInstance* out);
Rect quad_instance_bounds(const QuadInstance* instance);
