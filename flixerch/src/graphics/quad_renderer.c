#include "quad_renderer.h"
#include <dlib/math/geometry.h>
#include <dlib/platform/platform.h>
#include <dlib/utils/logger.h>
#include <dlib/memory/sarena.h>
#include <dlib/math/la.h>
#include <glad.h>
#include <string.h>
#include "shader.h"
#include "texture.h"
#include "gpu_buffer.h"
#include "vertex_array.h"

#define QUAD_RENDERER_SHADER_PATH_VS "./assets/shaders/quad.vs"
#define QUAD_RENDERER_SHADER_PATH_FS "./assets/shaders/quad.fs"
#define QUAD_RENDERER_SHADER_PATH_COMMON "./assets/shaders/common.glsl"

#define QUAD_RENDERER_MAX_SHADER_SIZE KB(4)

static struct QuadRendererContext {
    Shader shader;
    VertexArray vtx_arr;
    GpuBuffer buffer;
    u32 offset, max_instances;
    b8 initiated;
} ctx;

b8 quad_renderer_init(u32 max_quad_instances)
{
    if (ctx.initiated) return false;

    ScopeArena sa = sarena_get(NULL);

    Path vs_path      = path_cstr(QUAD_RENDERER_SHADER_PATH_VS);
    Path fs_path      = path_cstr(QUAD_RENDERER_SHADER_PATH_FS);
    Path commons_path = path_cstr(QUAD_RENDERER_SHADER_PATH_COMMON);

    if (!vs_path.len || !fs_path.len || !commons_path.len)
    {
        LOG_ERR("Something Went Wrong Creating The Paths For Shaders");
        sarena_release(&sa);
        return false;
    }

    String vs     = plat_file_read(&vs_path, sa.arena);
    if (!PLAT_SUCCESS) {
        LOG_ERR("Could Not Read Vertex Shader From " STR_FMT " because %s",
                STR_ARG(vs_path), PLAT_ERR_STR);
        sarena_release(&sa);
        return false;
    }

    String fs_    = plat_file_read(&fs_path, sa.arena);
    if (!PLAT_SUCCESS) {
        LOG_ERR("Could Not Read Fragment Shader From " STR_FMT " because %s",
                STR_ARG(fs_path), PLAT_ERR_STR);
        sarena_release(&sa);
        return false;
    }

    String common = plat_file_read(&commons_path, sa.arena);
    if (!PLAT_SUCCESS) {
        LOG_ERR("Could Not Read Common Shader From " STR_FMT " because %s",
                STR_ARG(commons_path), PLAT_ERR_STR);
        sarena_release(&sa);
        return false;
    }

    if (!vs.len || !fs_.len || !common.len) {
        LOG_ERR("Something Went Wrong Reading Shaders");
        sarena_release(&sa);
        return false;
    }

    String fs = str_concat(sa.arena, fs_, common);

    ctx.shader = shader_create_vf(vs, fs);
    if (!SHADER_SUCCESS)
    {
        ShaderStageType failed_type = shader_get_last_failed_type();
        // TODO: get it from shader
        const char* typestr = failed_type == SHADER_STAGE_FRAGMENT ? "Fragment" : "Vertex"; 
        LOG_ERR(
            "Quad Shaders (Type %s) Failed To Compile With Info Log: %s", 
            typestr,
            shader_get_info_log()
        );
        sarena_release(&sa);
        return false;
    }

    GpuBuffer buffer = gpu_buffer_create(
        GPU_BUFFER_USAGE_STREAM,
        max_quad_instances * sizeof(QuadInstance),
        NULL, 0
    );

    VertexArray va = vtx_arr_create_empty();

    ctx.buffer = buffer;
    ctx.vtx_arr         = va;
    ctx.offset = 0;
    ctx.max_instances   = max_quad_instances;

    gpu_buffer_bind_base(ctx.buffer, GPU_BUFFER_BASE_TARGET_STORAGE, RENDER_QUAD_SHADER_STORAGE_BINDING);

    sarena_release(&sa);

    ctx.initiated = true;

    return true;
}

void quad_renderer_shutdown(void)
{
    if (!ctx.initiated) return;
    shader_destroy(&ctx.shader);
    vtx_arr_destroy(&ctx.vtx_arr);
    gpu_buffer_destroy(&ctx.buffer);
    memset(&ctx, 0, sizeof(ctx));
}

void quad_renderer_begin_frame(void)
{
    // TODO: Passs to renderer.c when created!
    // shader_use(ctx.shader);

    // UVec2 screen_size = uvec2(framebuffer_w, framebuffer_h);
    // shader_set_uniform(ctx.shader_screen_size_loc, screen_size);
    // shader_set_uniform(ctx.shader_time_loc, time_secs);

    ctx.offset = 0;
    gpu_buffer_orphan(ctx.buffer);
}

u32 quad_renderer_upload(QuadInstance* instances, u32 instances_count)
{
    ASSERT(instances, "Instances Is NULL");
    ASSERT(ctx.offset + instances_count * sizeof(QuadInstance) <= ctx.max_instances * sizeof(QuadInstance), "Not Enough Space For More Instances");

    u32 base = ctx.offset / sizeof(QuadInstance);
    gpu_buffer_update(&ctx.buffer, ctx.offset, instances, instances_count * sizeof(QuadInstance));
    ctx.offset += instances_count * sizeof(QuadInstance);
    return base;
}

void quad_renderer_draw(u32 first, u32 count, Texture texture)
{
    shader_use(ctx.shader);
    texture_use(texture);
    vtx_arr_bind(ctx.vtx_arr);
    glDrawArraysInstancedBaseInstance(GL_TRIANGLE_STRIP, 0, 4, count, first);
}

static inline u32 make_instance_flags(u32 bg_colos_count, GradientType bg_grad_type, u32 border_cols_count, GradientType border_grad_type, b8 has_tex)
{
    u32 flags = 0;

    flags |= QUAD_RENDER_FLAG_BG_GRAD_TYPE(bg_grad_type);
    flags |= QUAD_RENDER_FLAG_BG_COLS_COUNT(bg_colos_count);
    flags |= QUAD_RENDER_FLAG_BORDER_GRAD_TYPE(border_grad_type);
    flags |= QUAD_RENDER_FLAG_BORDER_COLS_COUNT(border_cols_count);
    flags |= QUAD_RENDER_FLAG_HAS_TEXTURE(has_tex);

    return flags;
}

static inline f32 calaculate_instance_expand(b8 shadow_visible, Vec2 offset, f32 blur, f32 spread)
{
    return 1 + (shadow_visible ? blur + MAX(spread, 0) + vec2_max(vec2_abs(offset)) : 0);
}

void quad_instance_make(const Quad* quad, Rect clip, QuadInstance* out)
{
    ASSERT(quad && out, "Quad Or Out Args Is NULL");
    u32 flags = make_instance_flags(
        quad->background.colors_count,
        quad->background.gradient_type,
        quad->border.fill.colors_count,
        quad->border.fill.gradient_type,
        texture_is_valid(quad->texture)
    );

    Vec4 uv = vec2_is_zero(quad->uv.scale) ? vec4(0.0F, 0.0F, 1.0F, 1.0F) : quad->uv.v;
    out->rect             = quad->rect.v;
    out->radii            = quad->border.radii.r;
    out->fill             = uvec4_arr((u32*)quad->background.colors);
    out->border           = uvec4_arr((u32*)quad->border.fill.colors);
    out->shadow           = vec4(quad->shadow.offset.x, quad->shadow.offset.y, quad->shadow.blur_radius, quad->shadow.spread);
    out->uv               = uv;
    out->clip             = clip.v;
    out->border_thickness = quad->border.thickness;
    out->rotation         = quad->rotation;
    out->flags            = flags;
    out->shadow_color     = quad->shadow.color;
    out->tint             = quad->texture_tint == 0 ? COLOR_WHITE : quad->texture_tint;
    out->expand           = calaculate_instance_expand(quad->shadow.color != 0, quad->shadow.offset, quad->shadow.blur_radius, quad->shadow.spread);
    out->_pad[ 0 ]        = 0;
    out->_pad[ 1 ]        = 0;
}

Rect quad_instance_bounds(const QuadInstance* instance)
{
    Rect r = rect_arr(instance->rect.arr);
    Vec2 center = rect_center(r);
 
    r = rect_translate(r, vec2_neg(center));
    r = rect_scale_add_keep_center_v(r, instance->expand * 2);

    Vec2 corners [ 4 ] = { 0 };
    rect_get_corners(r, corners);

    for (u8 i = 0; i < 4; i++)
        corners[ i ] = vec2_add(vec2_rotate(corners[ i ], instance->rotation), center);

    f32 min_x = F32_MAX, max_x = F32_MIN, min_y = F32_MAX, max_y = F32_MIN;
    for (u8 i = 0; i < 4; i++)
    {
        Vec2 v = corners[ i ];
        min_x = MIN(min_x, v.x);
        max_x = MAX(max_x, v.x);
        min_y = MIN(min_y, v.y);
        max_y = MAX(max_y, v.y);
    }

    return rect(min_x, min_y, max_x - min_x, max_y - min_y);
}

