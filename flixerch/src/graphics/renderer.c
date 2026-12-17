#include <dlib/math/la.h>
#include <dlib/memory/larena.h>
#include <dlib/containers/stack.h>
#include <dlib/math/geometry.h>
#include <dlib/utils/logger.h>
#include <string.h>
#include <glad.h>

#include "renderer.h"
#include "gpu_buffer.h"
#include "quad_renderer.h"
#include "texture.h"

#define RENDERER_ARENA_RESERVE MB(512)

typedef struct RendererFrameGlobals {
    UVec2 framebuffer_size;
    f32 time_secs;
    f32 _pad;
} RendererFrameGlobals;

static struct RendererContext {
    LinearArena arena;
    b8 initiated, frame_started;
    RendererErr last_err;
    Stack instances;
    GpuBuffer globalUBO;
    u32 max_quads, rewind_mark;
    RendererStats stats;
    Rect clip;
} ctx;

#if defined(_DEBUG)
static void DEBUG_CALLBACK(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar *message, const void *user)
{
    UNUSED(length, user, source);
    LOG_DEBUG(
        "OpenGL: Message %s, Type: %s, ID: %u, Sevirity: %s",
        message,
        type == GL_DEBUG_TYPE_ERROR ? "Error" : 
        type == GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR ? "Deprecated" : 
        type == GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR ? "Undefined" : 
        type == GL_DEBUG_TYPE_PORTABILITY ? "Portability" : 
        type == GL_DEBUG_TYPE_PERFORMANCE ? "Performance" : 
        type == GL_DEBUG_TYPE_OTHER ? "Other" : "Unknown",
        id,
        severity == GL_DEBUG_SEVERITY_LOW ? "Low" : 
        severity == GL_DEBUG_SEVERITY_MEDIUM ? "Medium" : "High" 
    );
}
#endif

b8 renderer_init(u32 max_quads_per_frame)
{
    if (ctx.initiated)
    {
        ctx.last_err = REDNERER_ERR_ALREADY_INITIALIZED;
        return false;
    }
    
#if defined(_DEBUG)
    glEnable( GL_DEBUG_OUTPUT );
    glDebugMessageCallback(DEBUG_CALLBACK, NULL);
#endif

    if (!quad_renderer_init(max_quads_per_frame))
    {
        LOG_ERR("Quad Renderer Failed To Init");
        return false;
    }

    const u64 commit = sizeof(QuadInstance) * max_quads_per_frame;
    ctx.arena = larena_create(RENDERER_ARENA_RESERVE, commit);
    // All fixed sized array who lives across frames init here
    ctx.instances = stack_create(ctx.arena, sizeof(QuadInstance), max_quads_per_frame);
    
    // end fixed sized array who lives across frame
    ctx.rewind_mark = ctx.arena->used;
    

    ctx.globalUBO = gpu_buffer_create(GPU_BUFFER_USAGE_DYNAMIC, sizeof(RendererFrameGlobals), NULL, 0);
    gpu_buffer_bind_base(ctx.globalUBO, GPU_BUFFER_BASE_TARGET_UNIFORM, RENDER_GLOBAL_UNIFORM_BINDING);

    ctx.max_quads = max_quads_per_frame;
    ctx.initiated = true;
    
    return true;
}

void renderer_shutdown(void)
{
    if (!ctx.initiated)
    {
        ctx.last_err = REDNERER_ERR_NOT_INITIALIZED;
        return;
    }

    larena_destroy(&ctx.arena);
    gpu_buffer_destroy(&ctx.globalUBO);
    memset(&ctx, 0, sizeof(ctx));
    quad_renderer_shutdown();
}

b8 renderer_is_initialized(void)
{
    return ctx.initiated;
}

void renderer_begin_frame(u32 fb_width, u32 fb_height, f32 time_seconds)
{
    if (!ctx.initiated)
    {
        ctx.last_err = REDNERER_ERR_NOT_INITIALIZED;
        return;
    }
    if (ctx.frame_started) {
        // ERROR already started...
        return;
    }
    ctx.frame_started = true;
    
    memset(&ctx.stats, 0, sizeof(RendererStats));
    
    RendererFrameGlobals globals = {
        .framebuffer_size = uvec2(fb_width, fb_height),
        .time_secs       = time_seconds,
        ._pad            = 0
    };
    gpu_buffer_upload(&ctx.globalUBO, &globals, sizeof(RendererFrameGlobals));
    // upload to gpu... 
    
    glClear(GL_COLOR_BUFFER_BIT);
    glClearColor(0, 0, 0, 0);
    glEnable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_SCISSOR_TEST);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glViewport(0, 0, fb_width, fb_height);
    
    quad_renderer_begin_frame();
    
    ctx.clip = rect(0, 0, fb_width, fb_height);
}

void renderer_end_frame(void)
{
    if (!ctx.initiated)
    {
        ctx.last_err = REDNERER_ERR_NOT_INITIALIZED;
        return;
    }
    if (!ctx.frame_started) {
        // ERROR frame did not start started...
        return;
    }
    if (ctx.instances.count == 0) return;
    
    // TODO: addd culling and sorting and so on
    u32 base = quad_renderer_upload((QuadInstance*)ctx.instances.data, ctx.instances.count);
    UNUSED(base);
    quad_renderer_draw(0, ctx.instances.count, INVALID_TEXTURE);
    ctx.stats.draw_calls++;
    
    stack_clear(&ctx.instances);
    ctx.frame_started = false;
}

void renderer_quad(const Quad *q)
{
    if (!ctx.initiated)
    {
        ctx.last_err = REDNERER_ERR_NOT_INITIALIZED;
        return;
    }

    if (!ctx.frame_started) {
        // ERROR frame did not start started...
        return;
    }

    if (ctx.instances.count == ctx.max_quads)
    {
        // TODO: flush early
        ASSERT(false, "TOO MANY QUADS");
    }
    QuadInstance* inst = stack_push(&ctx.instances); 
    quad_instance_make(q, ctx.clip, inst);

    // TODO: cull here if not pop...
    ctx.stats.quads_submitted++;
}
