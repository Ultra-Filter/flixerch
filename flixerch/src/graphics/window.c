#include <dlib/containers/rqueue.h>
#include <dlib/platform/platform.h>
#include <dlib/utils/logger.h>

#include <glad.h>
#include <GLFW/glfw3.h>
#include <string.h>

#include "window.h"

#define WINDOW_ARENA_RESERVE_SIZE MB(10)
#define WINDOW_ARENA_INITIAL_COMMIT_SIZE KB(64)
#define WINDOW_EVENTS_INIT_CAP 32

#define WIN_ERR_RET_IF(cond, err, ret_val) \
    do { if (cond) { last_err = WINDOW_ERR_ ## err; LOG_DEBUG("(Widnow) %s", WINDOW_LAST_ERR_STR); return ret_val; } } while(false)
#define WIN_ERR_RETv_IF(cond, err) \
    do { if (cond) { last_err = WINDOW_ERR_ ## err; LOG_DEBUG("(Widnow) %s", WINDOW_LAST_ERR_STR); return; } } while(false)
#define WIN_ERR_RET(err, ret_val) \
    do { last_err = WINDOW_ERR_ ## err; LOG_DEBUG("(Widnow) %s", WINDOW_LAST_ERR_STR); return ret_val; } while(false)
#define WIN_ERR_RESET last_err = WINDOW_OK
#define EVENT_QUEUE_VALIDATE() \
    do { \
        if (rqlen(context.events) >= WINDOW_EVENT_QUEUE_CAPACITY) \
        { \
            last_err = WINDOW_ERR_TOO_MANY_QUEUED_EVENTS; \
            LOG_DEBUG("(Widnow) %s", WINDOW_LAST_ERR_STR); \
            rq_pop(&context.events, NULL); \
        }\
    } while(0)

#define WIN_ASSERT_INIT() \
    do { \
        if (!win_is_initialized()) { \
            last_err = WINDOW_ERR_NOT_INITIALIZED; \
            LOG_DEBUG("(Widnow) %s", WINDOW_LAST_ERR_STR); \
            ASSERT(0,"Window Not Init"); \
        }\
    }while(0)

static _Thread_local WindowErr last_err = WINDOW_OK;

static Key glfw_to_key_table[ GLFW_KEY_LAST ];

static struct WindowContext {
    b8 pressed [ KEY_COUNT ];
    b8 released[ KEY_COUNT ];
    b8 down    [ KEY_COUNT ];
    Mouse mouse;
    GLFWwindow* handle;
    u32 width, height, framebuffer_w, framebuffer_h;
    b8 focused, iconified, size_changed;
    char title [ WINDOW_TITLE_MAX_SIZE + 1 ];
    LinearArena arena;
    RingQueue events;
} context;

static MouseButton glfw_btn_to_btn(i32);
static i32 key_to_glfw_key(Key);
maybe_unused i32 btn_to_glfw_btn(MouseButton);
static Key glfw_key_to_key(i32);
static InputModifier glfw_mod_to_mod(int);

static void window_size_change_callback(GLFWwindow*, i32, i32);
static void window_key_callback(GLFWwindow*, i32, i32, i32, i32);
static void window_char_callback(GLFWwindow*, u32);
static void window_mouse_pos_callback(GLFWwindow*, f64, f64);
static void window_drop_callback(GLFWwindow*, i32, const char*[]);
static void window_framebuffer_size_callback(GLFWwindow*, i32, i32);
static void window_error_callback(i32, const char*);
static void window_mouse_button_callback(GLFWwindow*, i32, i32, i32);
static void window_mouse_scroll_callback(GLFWwindow*, f64, f64);
static void window_before_close_callback(GLFWwindow*);
static void window_content_scale_callback(GLFWwindow*, f32, f32);
static void window_focus_callback(GLFWwindow*, i32);
static void window_iconify_callback(GLFWwindow*, i32);
static void window_cursor_enter_callback(GLFWwindow*, i32);

static void window_frame_end(void)
{
    rq_reset(context.events);
    
    context.size_changed = false;
    
    memset(context.released, false, sizeof(context.released));
    memset(context.pressed, false, sizeof(context.pressed));
    memset(context.mouse.released, false, sizeof(context.mouse.released));
    memset(context.mouse.pressed, false, sizeof(context.mouse.pressed));

    context.mouse.dx = 0;
    context.mouse.dy = 0;
    
    context.mouse.scroll_x = 0;
    context.mouse.scroll_y = 0;
}

static inline void reverse_table(void)
{
    for (Key k = KEY_UNKNOWN; k < KEY_COUNT; k++)
    {
        i32 glfw_key = key_to_glfw_key(k);
        glfw_to_key_table[ glfw_key ] = k;
    }
}

b8 win_init(u32 w, u32 h, const char* title)
{
    WIN_ERR_RESET;
    WIN_ERR_RET_IF(win_is_initialized(), ALREADY_INITIALIZED, false);
    WIN_ERR_RET_IF(!title, NULL_TITLE, false);

    u64 titlen = strlen(title);
    WIN_ERR_RET_IF(titlen > WINDOW_TITLE_MAX_SIZE, TITLE_TOO_BIG, false);
    memcpy(context.title, title, titlen);
    context.title[titlen] = '\0';

    context.iconified = false;
    context.focused   = false;
    context.arena     = larena_create(
        WINDOW_ARENA_RESERVE_SIZE, 
        WINDOW_ARENA_INITIAL_COMMIT_SIZE
    );
    WIN_ERR_RET_IF(!LARENA_SUCCESS, ARENA_FAILED ,false);
    context.events = rq_create(WINDOW_EVENTS_INIT_CAP, sizeof(WindowEvent), context.arena);
    if(!RQ_SUCCESS){
        last_err = WINDOW_ERR_RING_QUEUE_FAILED; 
        larena_destroy(&context.arena);
        return false;
    } 
    
    glfwSetErrorCallback(window_error_callback);

    if (!glfwInit())
    {
        last_err = WINDOW_ERR_GLFW_INIT_FAILED;
        larena_destroy(&context.arena);
        context.events = NULL;
        return false;
    }
    
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);

    #if defined(GFX_API_OPENGL_330_CORE_PROFILE)
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    #endif

    #if defined(__APPLE__)
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    #endif

    context.handle = glfwCreateWindow((int)w, (int)h, context.title, NULL, NULL);
    if (!context.handle)
    {
        larena_destroy(&context.arena);
        context.events = NULL;
        glfwTerminate();
        WIN_ERR_RET(GLFW_WINDOW_CREATE_FAILED, false);
    }
        
    glfwSetWindowAttrib(context.handle, GLFW_RESIZABLE, GLFW_TRUE);
    
    glfwSetWindowSizeCallback(context.handle, window_size_change_callback);
    glfwSetWindowContentScaleCallback(context.handle, window_content_scale_callback);
    glfwSetFramebufferSizeCallback(context.handle, window_framebuffer_size_callback);
    
    glfwSetCharCallback(context.handle, window_char_callback);
    
    glfwSetKeyCallback(context.handle, window_key_callback);
    
    glfwSetCursorPosCallback(context.handle, window_mouse_pos_callback);
    glfwSetScrollCallback(context.handle, window_mouse_scroll_callback);
    glfwSetMouseButtonCallback(context.handle, window_mouse_button_callback);
    glfwSetCursorEnterCallback(context.handle, window_cursor_enter_callback);
    
    glfwSetDropCallback(context.handle, window_drop_callback);
    
    glfwSetWindowCloseCallback(context.handle, window_before_close_callback);
    glfwSetWindowFocusCallback(context.handle, window_focus_callback);
    glfwSetWindowIconifyCallback(context.handle, window_iconify_callback);

    glfwMakeContextCurrent(context.handle);

    if(!gladLoadGLLoader((GLADloadproc)(glfwGetProcAddress)))
    {
        larena_destroy(&context.arena);
        context.events = NULL;
        glfwDestroyWindow(context.handle);
        context.handle = NULL;
        glfwTerminate();
        WIN_ERR_RET(GLAD_INIT_FAILED, false);
    }

    LOG_INFO("(Window) GL Version: %s", glGetString(GL_VERSION));
    
    f64 mx, my;
    glfwGetCursorPos(context.handle, &mx, &my);

    context.mouse = (Mouse)
    {
        .x = mx,
        .y = my,
        .is_inside = mx >= 0 && mx < w && my >= 0 && my < h
    };

    context.focused = (GLFW_TRUE == glfwGetWindowAttrib(context.handle, GLFW_FOCUSED));
    context.iconified = (GLFW_TRUE == glfwGetWindowAttrib(context.handle, GLFW_ICONIFIED));

    int ww, wh, fbw, fbh;
    glfwGetWindowSize(context.handle, &ww, &wh);
    glfwGetFramebufferSize(context.handle, &fbw, &fbh);

    context.width = ww;
    context.height = wh;
    context.framebuffer_w = fbw;
    context.framebuffer_h = fbh;

    reverse_table();

    LOG_INFO("(Window) Window Created Successfully.");
    return true;
}

void win_shutdown(void)
{
    WIN_ERR_RESET;
    if (!context.handle) return;
    
    if (context.arena)
    {
        larena_destroy(&context.arena);
    }

    context.events = NULL;
    context.handle = NULL;
    
    glfwDestroyWindow(context.handle);
    glfwTerminate();
    
    memset(&context, 0, sizeof(context));
}

b8 win_is_initialized(void)
{
    return context.handle != NULL;
}

void win_poll_events(void)
{
    WIN_ASSERT_INIT();
    
    window_frame_end();
    
    glfwPollEvents();
}

void win_wait_events(f32 timeout)
{
    WIN_ASSERT_INIT();
    
    window_frame_end();
    glfwWaitEventsTimeout(timeout);
}

void win_swap_buffers(void)
{
    WIN_ASSERT_INIT();
    
    glfwSwapBuffers(context.handle);
}

void win_close(void)
{
    WIN_ASSERT_INIT();
    
    glfwSetWindowShouldClose(context.handle, GLFW_TRUE);
}

void win_cancel_close(void)
{
    WIN_ASSERT_INIT();
    
    glfwSetWindowShouldClose(context.handle, GLFW_FALSE);
}

void win_hide(void)
{
    WIN_ASSERT_INIT();
    
    glfwHideWindow(context.handle);
}

void win_show(void)
{
    WIN_ASSERT_INIT();
    
    glfwShowWindow(context.handle);
}

void win_focus(void)
{
    WIN_ASSERT_INIT();
    
    glfwFocusWindow(context.handle);
}

b8 win_set_title(const char *title)
{
    WIN_ERR_RESET;
    WIN_ASSERT_INIT();
    WIN_ERR_RET_IF(!title, NULL_TITLE, false);
    
    u32 len = strlen(title);
    
    WIN_ERR_RET_IF(len > WINDOW_TITLE_MAX_SIZE, TITLE_TOO_BIG, false);
    memmove(context.title, title, len);
    context.title[len] = '\0';
    
    glfwSetWindowTitle(context.handle, title);
    return true;
}

b8 win_set_title_str(String title)
{
    WIN_ERR_RESET;
    WIN_ASSERT_INIT();
    WIN_ERR_RET_IF(!title.bytes, NULL_TITLE, false);
    
    u32 len = title.len;
    
    WIN_ERR_RET_IF(len > WINDOW_TITLE_MAX_SIZE, TITLE_TOO_BIG, false);
    memmove(context.title, title.bytes, len);
    context.title[len] = '\0';
    
    glfwSetWindowTitle(context.handle, context.title);
    return true;
}

void win_set_vsync(b8 enabled)
{
    WIN_ASSERT_INIT();
    
    glfwSwapInterval(enabled ? 1 : 0);
}

void win_set_min_size(u32 w, u32 h)
{
    WIN_ASSERT_INIT();
    
    glfwSetWindowSizeLimits(context.handle, w, h, GLFW_DONT_CARE, GLFW_DONT_CARE);
}

b8 win_should_close(void)
{
    WIN_ASSERT_INIT();
    
    return (b8)glfwWindowShouldClose(context.handle);
}

b8 win_size_changed(void)
{
    return context.size_changed;
}

b8 win_is_focused(void)
{
    return context.focused;
}

b8 win_is_minimized(void)
{
    return context.iconified;
}

u32 win_width(void)
{
    return context.width;
}

u32 win_height(void)
{
    return context.height;
}

u32 win_framebuffer_w(void)
{
    return context.framebuffer_w;
}

u32 win_framebuffer_h(void)
{
    return context.framebuffer_h;
}

const char * win_title(void)
{
    return (const char *)context.title;
}

const Mouse *win_mouse(void)
{
    return &context.mouse;
}

b8 win_next_event(WindowEvent *out)
{
    WIN_ERR_RESET;
    WIN_ASSERT_INIT();

    if (!out) return false;
    if (rq_is_empty(context.events)) return false;
    return rq_pop(&context.events, out);
}

b8 win_key_pressed(Key key)
{
    if (key > KEY_UNKNOWN && key < KEY_COUNT) 
        return context.pressed[ key ];
    return false;
}

b8 win_key_released(Key key)
{
    if (key > KEY_UNKNOWN && key < KEY_COUNT) 
        return context.released[ key ];
    return false;
}

b8 win_key_down(Key key)
{
    if (key > KEY_UNKNOWN && key < KEY_COUNT) 
        return context.down[ key ];
    return false;
}

b8 win_key_up(Key key)
{
    if (key > KEY_UNKNOWN && key < KEY_COUNT) 
        return !context.down[ key ];
    return true;
}

WindowErr win_error(void)
{
    return last_err;
}

const char* win_err_str(WindowErr err)
{
    static const char* window_error_strings [ WINDOW_ERR_COUNT ] = {
        [WINDOW_ERR_NO_ERROR]                  = "No Error",
        [WINDOW_ERR_NULL_TITLE]                = "Title Argument is NULL",
        [WINDOW_ERR_TITLE_TOO_BIG]             = "Title Argument size is too big (Bigger then WINDOW_TITLE_MAX_SIZE)",
        [WINDOW_ERR_GLFW_INIT_FAILED]          = "Initialization of GLFW failed",
        [WINDOW_ERR_GLFW_WINDOW_CREATE_FAILED] = "GLFW Window Creation failed",
        [WINDOW_ERR_GLFW_UNKNOWN_ERROR]        = "Unknown GLFW Flag or Error recieved",
        [WINDOW_ERR_GLAD_INIT_FAILED]          = "Initialization of GLAD failed",
        [WINDOW_ERR_ALREADY_INITIALIZED]       = "Try to initialize an already initialized GLFW window",
        [WINDOW_ERR_NOT_INITIALIZED]           = "Try to use window before Initialization",
        [WINDOW_ERR_ARENA_FAILED]              = "Arena Internal Error (You can query the error using LARENA_LAST_ERR_STR)",
        [WINDOW_ERR_RING_QUEUE_FAILED]         = "Ring Queue Internal Error (You can query the error using RQ_LAST_ERR_STR)",
        [WINDOW_ERR_TOO_MANY_FILES_DROPPED]    = "Files Dropped exceeds the max amount allowed. (a.k.a WINDOW_MAX_FILE_PATH_DROPPED)",
        [WINDOW_ERR_DROPPED_FILE_PATH_TOO_BIG] = "File Path exceed the max size of a valid path. (a.k.a WINDOW_MAX_FILE_PATH_SIZE)",
        [WINDOW_ERR_TOO_MANY_QUEUED_EVENTS]    = "Too many events issued in a single frame, (old ignored) - You can try increase WINDOW_EVENT_QUEUE_CAPACITY",
    };
    if (err >= 0 && err < WINDOW_ERR_COUNT)
        return window_error_strings[ err ];
    return "Window Error Unknown";
}

void win_clear_error(void)
{
    last_err = WINDOW_OK;
}

static void window_size_change_callback(GLFWwindow* win, i32 w, i32 h)
{
    EVENT_QUEUE_VALIDATE();

    context.width        = w;
    context.height       = h;
    context.size_changed = true;

    WindowEvent e = {
        .type      = WINDOW_EVENT_TYPE_RESIZED,
        .resize_event.w    = w,
        .resize_event.h    = h,
        .timestamp = plat_time_ticks()
    };
    
    b8 res = rq_push(&context.events, &e);
    if (!res) last_err = WINDOW_ERR_RING_QUEUE_FAILED;

    UNUSED(win);
}

static void window_key_callback(GLFWwindow* win, i32 key, i32 scancode, i32 action, i32 mods)
{
    EVENT_QUEUE_VALIDATE();

    WindowEvent e = { 0 };
    Key k = glfw_key_to_key(key);

    if (k == KEY_UNKNOWN) return;
    
    if (action == GLFW_PRESS)
    {
        context.pressed[ k ] = true;
        context.down[ k ]    = true;
        e.type = WINDOW_EVENT_TYPE_KEY_PRESSED;
    }
    else if (action == GLFW_RELEASE)
    {
        context.released[ k ] = true;
        context.down[ k ]     = false;
        e.type = WINDOW_EVENT_TYPE_KEY_RELEASED;
    }
    else if (action == GLFW_REPEAT)
    {
        context.down[ k ] = true;
        e.type = WINDOW_EVENT_TYPE_KEY_REPEAT;
    }
    else
    {
        last_err = WINDOW_ERR_GLFW_UNKNOWN_ERROR;
        return;
    }

    e.key_event.key   = k;
    e.key_event.mods  = glfw_mod_to_mod(mods);
    e.timestamp = plat_time_ticks();
    
    if(!rq_push(&context.events, &e))
    {
        last_err = WINDOW_ERR_RING_QUEUE_FAILED;
    }

    UNUSED(win, scancode);
}

static void window_char_callback(GLFWwindow* win, u32 codepoint)
{
    EVENT_QUEUE_VALIDATE();

    WindowEvent e = {
        .type           = WINDOW_EVENT_TYPE_TEXT_INPUT,
        .timestamp      = plat_time_ticks(),
        .text_event.codepoint = codepoint
    };

    if (!rq_push(&context.events, &e))
    {
        last_err = WINDOW_ERR_RING_QUEUE_FAILED;
    }

    UNUSED(win);
}

static void window_mouse_pos_callback(GLFWwindow* win, f64 x, f64 y)
{
    EVENT_QUEUE_VALIDATE();

    f64 dx = x - context.mouse.x;
    f64 dy = y - context.mouse.y;

    context.mouse.x  = x;
    context.mouse.y  = y;
    context.mouse.dx += dx;
    context.mouse.dy += dy;

    WindowEvent e = {
        .type          = WINDOW_EVENT_TYPE_MOUSE_MOVE,
        .timestamp     = plat_time_ticks(),
        .mouse_move_event.dx = dx,
        .mouse_move_event.dy = dy,
        .mouse_move_event.x  = x,
        .mouse_move_event.y  = y
    };

    if (!rq_push(&context.events, &e))
    {
        last_err = WINDOW_ERR_RING_QUEUE_FAILED;
    }

    UNUSED(win);
}

#define WINDOW_MAX_FILE_PATH_DROPPED 16
#define WINDOW_MAX_FILE_PATH_SIZE 256

static void window_drop_callback(GLFWwindow* win, i32 count, const char* paths[])
{
    EVENT_QUEUE_VALIDATE();
    
    static char files_cstrs [WINDOW_MAX_FILE_PATH_DROPPED][WINDOW_MAX_FILE_PATH_SIZE + 1] = { 0 };
    static String files[WINDOW_MAX_FILE_PATH_DROPPED] = { 0 };

    if (count > WINDOW_MAX_FILE_PATH_DROPPED)
    {
        last_err = WINDOW_ERR_TOO_MANY_FILES_DROPPED;
    }

    i32 c = 0;

    for (i32 i = 0; c < WINDOW_MAX_FILE_PATH_DROPPED && i < count; i++)
    {
        u32 len = strlen(paths[i]);
        if (len > WINDOW_MAX_FILE_PATH_SIZE)
        {
            last_err = WINDOW_ERR_DROPPED_FILE_PATH_TOO_BIG;
            continue;
        }

        memcpy(files_cstrs[c], paths[i], len);
        files_cstrs[c][len] = '\0';
        files[ c ] = str_cstr(files_cstrs[ c ]);
        c++;
    }

    WindowEvent e = {
        .type = WINDOW_EVENT_TYPE_FILE_DROPPED,
        .timestamp = plat_time_ticks(),
        .file_drop_event.count = c,
        .file_drop_event.paths = files
    };

    if (!rq_push(&context.events, &e))
    {
        last_err = WINDOW_ERR_RING_QUEUE_FAILED;
    }

    UNUSED(win);
}

static void window_framebuffer_size_callback(GLFWwindow* win, i32 w, i32 h)
{
    EVENT_QUEUE_VALIDATE();
    
    context.framebuffer_w = w;
    context.framebuffer_h = h;
    context.size_changed  = true;

    WindowEvent e = {
        .type      = WINDOW_EVENT_TYPE_FRAMEBUFFER_RESIZED,
        .resize_event.w    = w,
        .resize_event.h    = h,
        .timestamp = plat_time_ticks()
    };
    
    if (!rq_push(&context.events, &e)) last_err = WINDOW_ERR_RING_QUEUE_FAILED;
    
    UNUSED(win);
}

static void window_error_callback(i32 errcode, const char* errmsg)
{
    LOG_ERR("(Window) GLFW Error: %s", errmsg);
    UNUSED(errcode, errmsg);
}

static void window_mouse_button_callback(GLFWwindow* win, i32 btn, i32 action, i32 mods)
{
    EVENT_QUEUE_VALIDATE();
    
    WindowEvent e = { 0 };
    MouseButton b = glfw_btn_to_btn(btn);

    if (b == MOUSE_BUTTON_UNKNOWN) return;
    
    if (action == GLFW_PRESS)
    {
        context.mouse.pressed[ b ] = true;
        context.mouse.down   [ b ] = true;
        e.type = WINDOW_EVENT_TYPE_MOUSE_BUTTON_PRESSED;
    }
    else if (action == GLFW_RELEASE)
    {
        context.mouse.released[ b ] = true;
        context.mouse.down   [ b ] = false;
        e.type = WINDOW_EVENT_TYPE_MOUSE_BUTTON_RELEASED;
    }
    else
    {
        last_err = WINDOW_ERR_GLFW_UNKNOWN_ERROR;
        return;
    }

    f64 mx, my;
    glfwGetCursorPos(context.handle, &mx, &my);

    e.mouse_button_event.button = b;
    e.mouse_button_event.mods   = glfw_mod_to_mod(mods);
    e.mouse_button_event.x      = mx;
    e.mouse_button_event.y      = my;
    e.timestamp           = plat_time_ticks();
    
    if(!rq_push(&context.events, &e))
    {
        last_err = WINDOW_ERR_RING_QUEUE_FAILED;
    }

    UNUSED(win);
}

static void window_mouse_scroll_callback(GLFWwindow* win, f64 sx, f64 sy)
{
    EVENT_QUEUE_VALIDATE();
    
    context.mouse.scroll_x += sx;
    context.mouse.scroll_y += sy;

    WindowEvent e = {
        .type = WINDOW_EVENT_TYPE_MOUSE_SCROLL,
        .timestamp = plat_time_ticks(),
        .scroll_event.dx = sx,
        .scroll_event.dy = sy
    };

    if(!rq_push(&context.events, &e))
    {
        last_err = WINDOW_ERR_RING_QUEUE_FAILED;
    }
    
    UNUSED(win);
}

static void window_before_close_callback(GLFWwindow* win)
{
    EVENT_QUEUE_VALIDATE();
    
    WindowEvent e = {
        .type = WINDOW_EVENT_TYPE_CLOSE_REQUESTED,
        .timestamp = plat_time_ticks()
    };

    if(!rq_push(&context.events, &e))
    {
        last_err = WINDOW_ERR_RING_QUEUE_FAILED;
    }

    UNUSED(win);
}

static void window_content_scale_callback(GLFWwindow* win, f32 sx, f32 sy)
{
    EVENT_QUEUE_VALIDATE();
    
    WindowEvent e = {
        .type = WINDOW_EVENT_TYPE_CONTENT_SCALED,
        .timestamp = plat_time_ticks(),
        .scale_event.sx = sx, 
        .scale_event.sy = sy 
    };

    if(!rq_push(&context.events, &e))
    {
        last_err = WINDOW_ERR_RING_QUEUE_FAILED;
    }
    UNUSED(win, sx, sy);
}

static void window_focus_callback(GLFWwindow* win, i32 focused)
{
    EVENT_QUEUE_VALIDATE();
    
    WindowEvent e = {
        .timestamp = plat_time_ticks(),
    };

    if (focused == GLFW_TRUE)
    {
        e.type = WINDOW_EVENT_TYPE_FOCUS_GAINED;
        context.focused = true;
    }
    else
    {
        e.type = WINDOW_EVENT_TYPE_FOCUS_LOST;
        context.focused = false;

        memset(context.down,           false, sizeof(context.down));
        memset(context.released,       false, sizeof(context.released));
        memset(context.pressed,        false, sizeof(context.pressed));
        memset(context.mouse.down,     false, sizeof(context.mouse.down));
        memset(context.mouse.released, false, sizeof(context.mouse.released));
        memset(context.mouse.pressed,  false, sizeof(context.mouse.pressed));
    }

    if(!rq_push(&context.events, &e))
    {
        last_err = WINDOW_ERR_RING_QUEUE_FAILED;
    }   

    UNUSED(win);
}

static void window_iconify_callback(GLFWwindow* win, i32 iconfiy)
{
    EVENT_QUEUE_VALIDATE();
    
    WindowEvent e = {
        .timestamp = plat_time_ticks(),
    };

    if (iconfiy == GLFW_TRUE)
    {
        e.type = WINDOW_EVENT_TYPE_MINIMIZED;
        context.iconified = true;
    }
    else
    {
        e.type = WINDOW_EVENT_TYPE_RESTORED;
        context.iconified = false;
    }

    if(!rq_push(&context.events, &e))
    {
        last_err = WINDOW_ERR_RING_QUEUE_FAILED;
    } 
    
    UNUSED(win);
}

static void window_cursor_enter_callback(GLFWwindow* win, i32 entered)
{
    EVENT_QUEUE_VALIDATE();
    
    context.mouse.is_inside = (entered == GLFW_TRUE);
    WindowEvent e = {
        .type = (entered == GLFW_TRUE) ? WINDOW_EVENT_TYPE_MOUSE_ENTER : WINDOW_EVENT_TYPE_MOUSE_LEAVE,
        .timestamp = plat_time_ticks()
    };
    
    if(!rq_push(&context.events, &e))
    {
        last_err = WINDOW_ERR_RING_QUEUE_FAILED;
    }

    UNUSED(win);
}

static i32 glfw_keys_table[ KEY_COUNT ] = 
{
    [KEY_UNKNOWN]       = -1,
    [KEY_SPACE]         = GLFW_KEY_SPACE,
    [KEY_APOSTROPHE]    = GLFW_KEY_APOSTROPHE,
    [KEY_COMMA]         = GLFW_KEY_COMMA,
    [KEY_MINUS]         = GLFW_KEY_MINUS,
    [KEY_PERIOD]        = GLFW_KEY_PERIOD,
    [KEY_SLASH]         = GLFW_KEY_SLASH,
    [KEY_0]             = GLFW_KEY_0,
    [KEY_1]             = GLFW_KEY_1,
    [KEY_2]             = GLFW_KEY_2,
    [KEY_3]             = GLFW_KEY_3,
    [KEY_4]             = GLFW_KEY_4,
    [KEY_5]             = GLFW_KEY_5,
    [KEY_6]             = GLFW_KEY_6,
    [KEY_7]             = GLFW_KEY_7,
    [KEY_8]             = GLFW_KEY_8,
    [KEY_9]             = GLFW_KEY_9,
    [KEY_SEMICOLON]     = GLFW_KEY_SEMICOLON,
    [KEY_EQUAL]         = GLFW_KEY_EQUAL,
    [KEY_A]             = GLFW_KEY_A,
    [KEY_B]             = GLFW_KEY_B,
    [KEY_C]             = GLFW_KEY_C,
    [KEY_D]             = GLFW_KEY_D,
    [KEY_E]             = GLFW_KEY_E,
    [KEY_F]             = GLFW_KEY_F,
    [KEY_G]             = GLFW_KEY_G,
    [KEY_H]             = GLFW_KEY_H,
    [KEY_I]             = GLFW_KEY_I,
    [KEY_J]             = GLFW_KEY_J,
    [KEY_K]             = GLFW_KEY_K,
    [KEY_L]             = GLFW_KEY_L,
    [KEY_M]             = GLFW_KEY_M,
    [KEY_N]             = GLFW_KEY_N,
    [KEY_O]             = GLFW_KEY_O,
    [KEY_P]             = GLFW_KEY_P,
    [KEY_Q]             = GLFW_KEY_Q,
    [KEY_R]             = GLFW_KEY_R,
    [KEY_S]             = GLFW_KEY_S,
    [KEY_T]             = GLFW_KEY_T,
    [KEY_U]             = GLFW_KEY_U,
    [KEY_V]             = GLFW_KEY_V,
    [KEY_W]             = GLFW_KEY_W,
    [KEY_X]             = GLFW_KEY_X,
    [KEY_Y]             = GLFW_KEY_Y,
    [KEY_Z]             = GLFW_KEY_Z,
    [KEY_LEFT_BRACKET]  = GLFW_KEY_LEFT_BRACKET,
    [KEY_BACKSLASH]     = GLFW_KEY_BACKSLASH,
    [KEY_RIGHT_BRACKET] = GLFW_KEY_RIGHT_BRACKET,
    [KEY_GRAVE_ACCENT]  = GLFW_KEY_GRAVE_ACCENT,
    [KEY_WORLD_1]       = GLFW_KEY_WORLD_1,
    [KEY_WORLD_2]       = GLFW_KEY_WORLD_2,
    [KEY_ESCAPE]        = GLFW_KEY_ESCAPE,
    [KEY_ENTER]         = GLFW_KEY_ENTER,
    [KEY_TAB]           = GLFW_KEY_TAB,
    [KEY_BACKSPACE]     = GLFW_KEY_BACKSPACE,
    [KEY_INSERT]        = GLFW_KEY_INSERT,
    [KEY_DELETE]        = GLFW_KEY_DELETE,
    [KEY_RIGHT]         = GLFW_KEY_RIGHT,
    [KEY_LEFT]          = GLFW_KEY_LEFT,
    [KEY_DOWN]          = GLFW_KEY_DOWN,
    [KEY_UP]            = GLFW_KEY_UP,
    [KEY_PAGE_UP]       = GLFW_KEY_PAGE_UP,
    [KEY_PAGE_DOWN]     = GLFW_KEY_PAGE_DOWN,
    [KEY_HOME]          = GLFW_KEY_HOME,
    [KEY_END]           = GLFW_KEY_END,
    [KEY_CAPS_LOCK]     = GLFW_KEY_CAPS_LOCK,
    [KEY_SCROLL_LOCK]   = GLFW_KEY_SCROLL_LOCK,
    [KEY_NUM_LOCK]      = GLFW_KEY_NUM_LOCK,
    [KEY_PRINT_SCREEN]  = GLFW_KEY_PRINT_SCREEN,
    [KEY_PAUSE]         = GLFW_KEY_PAUSE,
    [KEY_F1]            = GLFW_KEY_F1,
    [KEY_F2]            = GLFW_KEY_F2,
    [KEY_F3]            = GLFW_KEY_F3,
    [KEY_F4]            = GLFW_KEY_F4,
    [KEY_F5]            = GLFW_KEY_F5,
    [KEY_F6]            = GLFW_KEY_F6,
    [KEY_F7]            = GLFW_KEY_F7,
    [KEY_F8]            = GLFW_KEY_F8,
    [KEY_F9]            = GLFW_KEY_F9,
    [KEY_F10]           = GLFW_KEY_F10,
    [KEY_F11]           = GLFW_KEY_F11,
    [KEY_F12]           = GLFW_KEY_F12,
    [KEY_F13]           = GLFW_KEY_F13,
    [KEY_F14]           = GLFW_KEY_F14,
    [KEY_F15]           = GLFW_KEY_F15,
    [KEY_F16]           = GLFW_KEY_F16,
    [KEY_F17]           = GLFW_KEY_F17,
    [KEY_F18]           = GLFW_KEY_F18,
    [KEY_F19]           = GLFW_KEY_F19,
    [KEY_F20]           = GLFW_KEY_F20,
    [KEY_F21]           = GLFW_KEY_F21,
    [KEY_F22]           = GLFW_KEY_F22,
    [KEY_F23]           = GLFW_KEY_F23,
    [KEY_F24]           = GLFW_KEY_F24,
    [KEY_F25]           = GLFW_KEY_F25,
    [KEY_KP_0]          = GLFW_KEY_KP_0,
    [KEY_KP_1]          = GLFW_KEY_KP_1,
    [KEY_KP_2]          = GLFW_KEY_KP_2,
    [KEY_KP_3]          = GLFW_KEY_KP_3,
    [KEY_KP_4]          = GLFW_KEY_KP_4,
    [KEY_KP_5]          = GLFW_KEY_KP_5,
    [KEY_KP_6]          = GLFW_KEY_KP_6,
    [KEY_KP_7]          = GLFW_KEY_KP_7,
    [KEY_KP_8]          = GLFW_KEY_KP_8,
    [KEY_KP_9]          = GLFW_KEY_KP_9,
    [KEY_KP_DECIMAL]    = GLFW_KEY_KP_DECIMAL,
    [KEY_KP_DIVIDE]     = GLFW_KEY_KP_DIVIDE,
    [KEY_KP_MULTIPLY]   = GLFW_KEY_KP_MULTIPLY,
    [KEY_KP_SUBTRACT]   = GLFW_KEY_KP_SUBTRACT,
    [KEY_KP_ADD]        = GLFW_KEY_KP_ADD,
    [KEY_KP_ENTER]      = GLFW_KEY_KP_ENTER,
    [KEY_KP_EQUAL]      = GLFW_KEY_KP_EQUAL,
    [KEY_LEFT_SHIFT]    = GLFW_KEY_LEFT_SHIFT,
    [KEY_LEFT_CONTROL]  = GLFW_KEY_LEFT_CONTROL,
    [KEY_LEFT_ALT]      = GLFW_KEY_LEFT_ALT,
    [KEY_LEFT_SUPER]    = GLFW_KEY_LEFT_SUPER,
    [KEY_RIGHT_SHIFT]   = GLFW_KEY_RIGHT_SHIFT,
    [KEY_RIGHT_CONTROL] = GLFW_KEY_RIGHT_CONTROL,
    [KEY_RIGHT_ALT]     = GLFW_KEY_RIGHT_ALT,
    [KEY_RIGHT_SUPER]   = GLFW_KEY_RIGHT_SUPER,
    [KEY_MENU]          = GLFW_KEY_MENU
};

static inline i32 key_to_glfw_key(Key key)
{
    if (key > 0 && key < KEY_COUNT) return glfw_keys_table[ key ];
    else return -1;
}

static i32 glfw_buttons[ MOUSE_BUTTON_COUNT ] = {
    [MOUSE_BUTTON_UNKNOWN] = -1,
    [MOUSE_BUTTON_LEFT]    = GLFW_MOUSE_BUTTON_LEFT,
    [MOUSE_BUTTON_RIGHT]   = GLFW_MOUSE_BUTTON_RIGHT,
    [MOUSE_BUTTON_MIDDLE]  = GLFW_MOUSE_BUTTON_MIDDLE,
    [MOUSE_BUTTON_4]       = GLFW_MOUSE_BUTTON_4,
    [MOUSE_BUTTON_5]       = GLFW_MOUSE_BUTTON_5,
    [MOUSE_BUTTON_6]       = GLFW_MOUSE_BUTTON_6,
    [MOUSE_BUTTON_7]       = GLFW_MOUSE_BUTTON_7,
    [MOUSE_BUTTON_8]       = GLFW_MOUSE_BUTTON_8,
};

inline i32 btn_to_glfw_btn(MouseButton btn)
{
    if (btn > 0 && btn < MOUSE_BUTTON_COUNT) return glfw_buttons[ btn ];
    else return -1;
}

static MouseButton glfw_btn_to_btn(i32 glfw_btn)
{
    MouseButton btn = MOUSE_BUTTON_UNKNOWN;

    switch (glfw_btn)
    {
        case GLFW_MOUSE_BUTTON_LEFT  : return MOUSE_BUTTON_LEFT;
        case GLFW_MOUSE_BUTTON_RIGHT : return MOUSE_BUTTON_RIGHT;
        case GLFW_MOUSE_BUTTON_MIDDLE: return MOUSE_BUTTON_MIDDLE;
        case GLFW_MOUSE_BUTTON_4     : return MOUSE_BUTTON_4;
        case GLFW_MOUSE_BUTTON_5     : return MOUSE_BUTTON_5;
        case GLFW_MOUSE_BUTTON_6     : return MOUSE_BUTTON_6;
        case GLFW_MOUSE_BUTTON_7     : return MOUSE_BUTTON_7;
        case GLFW_MOUSE_BUTTON_8     : return MOUSE_BUTTON_8;
        default: break;
    }

    return btn;
}

static Key glfw_key_to_key(i32 glfw_key)
{
    Key key = KEY_UNKNOWN;
    if (glfw_key >= 0 && glfw_key < GLFW_KEY_LAST) return glfw_to_key_table[ glfw_key ];
    return key;
}

static InputModifier glfw_mod_to_mod(int glfw_mod)
{
    return (InputModifier)glfw_mod;
}
