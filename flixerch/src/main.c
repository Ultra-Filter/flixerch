#include <dlib/utils/logger.h>
#include <dlib/platform/platform.h>
#include <dlib/memory/sarena.h>
#include <dlib/math/geometry.h>
#include <dlib/utils/profiler.h>
#include "graphics/window.h"
#include "graphics/renderer.h"

static void init_logger(void)
{
    LogConfig log_config = LOG_DEFAULT_CONFIG;
    log_config.file_mode = LOG_FILE_MODE_APPEND;
    log_config.streams[ LOG_STREAM_CONSOLE ].level = LOG_LEVEL_TRACE;
    log_init(&log_config);
}

int main (void)
{
    const GradientType grads [] = {
        GRAD_TYPE_NONE,
        GRAD_TYPE_LINEAR_HORIZONTAL,
        GRAD_TYPE_LINEAR_VERTICAL,
        GRAD_TYPE_LINEAR_RADIAL,
        GRAD_TYPE_LINEAR_CONE,
        GRAD_TYPE_LINEAR_DIAG_FORWARD,
        GRAD_TYPE_LINEAR_DIAG_BACKWORD,
        GRAD_TYPE_CUBIC_HORIZONTAL,
        GRAD_TYPE_CUBIC_VERTICAL,
        GRAD_TYPE_CUBIC_RADIAL,
        GRAD_TYPE_CUBIC_CONE,
        GRAD_TYPE_CUBIC_DIAG_FORWARD,
        GRAD_TYPE_CUBIC_DIAG_BACKWORD,
        GRAD_TYPE_EASE_HORIZONTAL,
        GRAD_TYPE_EASE_VERTICAL,
        GRAD_TYPE_EASE_RADIAL,
        GRAD_TYPE_EASE_CONE,
        GRAD_TYPE_EASE_DIAG_FORWARD,
        GRAD_TYPE_EASE_DIAG_BACKWORD,
    };

    sarena_init(GB(1));
    init_logger();

    Profiler prof = profiler_create(MB(16), NULL);
    PROFILER_BEGIN(prof, "main");

    PROFILER_BEGIN(prof, "win init");
    win_init(800, 600, "My Window");
    PROFILER_END(prof);

    u32 fbw = win_framebuffer_w();
    u32 fbh = win_framebuffer_h();

    PROFILER_BEGIN(prof, "renderer init");
    renderer_init(10);
    PROFILER_END(prof);

    win_show();
    f64 elapsed = 0.0;
    u64 frames  = 0;

    f64 curr_tick = (f64)plat_time_ticks();
    f64 last_ticks = (f64)curr_tick;

    ScopeArena sa = sarena_get(NULL);

    while (!win_should_close())
    {
        PROFILER_BEGIN(prof, "Frame");

        curr_tick = (f64)plat_time_ticks();
        f64 dt = (curr_tick - last_ticks) / plat_time_freq();
        last_ticks = curr_tick;
        elapsed += dt; frames++;

        if (elapsed >= 0.5)
        {
            u32 mark = sa.arena->used;
            f64 avg_fps = frames / elapsed;

            String fps_str = str_fmt(sa.arena, "FPS: %.1f", avg_fps);

            elapsed = 0.0;
            frames = 0.0;

            win_set_title_str(fps_str);
            larena_rewind(sa.arena, mark);
        }
        win_poll_events();

        WindowEvent e;
        while (win_next_event(&e))
        {
            if (e.type == WINDOW_EVENT_TYPE_FRAMEBUFFER_RESIZED)
            {
                fbw = e.resize_event.w; fbh = e.resize_event.h;
            }
            else if (e.type == WINDOW_EVENT_TYPE_KEY_PRESSED && e.key_event.key == KEY_ESCAPE)
            {
                win_close();
            }
        }

        PROFILER_BEGIN(prof, "Frame-rendering");
        renderer_begin_frame(fbw, fbh, plat_time_ticks() / (f32) plat_time_freq());

        Quad q = { 0 };
        q.background.colors[ 0 ] = COLOR_RED;
        q.background.colors[ 1 ] = COLOR_GREEN;
        q.background.colors[ 2 ] = COLOR_BLUE;
        q.background.colors[ 3 ] = COLOR_RED;
        q.background.colors_count = 4;
        q.background.gradient_type = grads[ 6 ];

        q.rect = rect(100, 100, 700, 500);
        renderer_quad(&q);
        renderer_end_frame();

        PROFILER_END(prof);

        win_swap_buffers();

        PROFILER_END(prof);
    }

    renderer_shutdown();
    win_shutdown();



    PROFILER_END(prof);

    profiler_summary(prof);
    profiler_destroy(&prof);

    sarena_shutdown();

    log_shutdown();

   return 0;
}
