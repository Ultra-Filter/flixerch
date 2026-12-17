#pragma once

#include <dlib/def.h>
#include <dlib/utils/str.h>
#include "input.h"

#define WINDOW_TITLE_MAX_SIZE 256
#define WINDOW_EVENT_QUEUE_CAPACITY 256

typedef enum WindowErr {
    WINDOW_ERR_NO_ERROR,
    WINDOW_ERR_NULL_TITLE,
    WINDOW_ERR_TITLE_TOO_BIG,
    WINDOW_ERR_GLFW_INIT_FAILED,
    WINDOW_ERR_GLFW_WINDOW_CREATE_FAILED,
    WINDOW_ERR_GLFW_UNKNOWN_ERROR,
    WINDOW_ERR_GLAD_INIT_FAILED,
    WINDOW_ERR_ALREADY_INITIALIZED,
    WINDOW_ERR_NOT_INITIALIZED,
    WINDOW_ERR_ARENA_FAILED,
    WINDOW_ERR_RING_QUEUE_FAILED,
    WINDOW_ERR_TOO_MANY_FILES_DROPPED,
    WINDOW_ERR_DROPPED_FILE_PATH_TOO_BIG,
    WINDOW_ERR_TOO_MANY_QUEUED_EVENTS,
    WINDOW_ERR_COUNT
} WindowErr;

#define WINDOW_OK WINDOW_ERR_NO_ERROR

typedef enum WindowEventType {
    WINDOW_EVENT_TYPE_KEY_PRESSED,
    WINDOW_EVENT_TYPE_KEY_RELEASED,
    WINDOW_EVENT_TYPE_KEY_REPEAT,
    WINDOW_EVENT_TYPE_TEXT_INPUT,
    WINDOW_EVENT_TYPE_MOUSE_MOVE,
    WINDOW_EVENT_TYPE_MOUSE_BUTTON_PRESSED,
    WINDOW_EVENT_TYPE_MOUSE_BUTTON_RELEASED,
    WINDOW_EVENT_TYPE_MOUSE_SCROLL,
    WINDOW_EVENT_TYPE_MOUSE_ENTER,
    WINDOW_EVENT_TYPE_MOUSE_LEAVE,
    WINDOW_EVENT_TYPE_CLOSE_REQUESTED,
    WINDOW_EVENT_TYPE_RESIZED,
    WINDOW_EVENT_TYPE_FRAMEBUFFER_RESIZED,
    WINDOW_EVENT_TYPE_CONTENT_SCALED,
    WINDOW_EVENT_TYPE_FOCUS_GAINED,
    WINDOW_EVENT_TYPE_FOCUS_LOST,
    WINDOW_EVENT_TYPE_MINIMIZED,
    WINDOW_EVENT_TYPE_RESTORED,
    WINDOW_EVENT_TYPE_FILE_DROPPED,
    WINDOW_EVENT_TYPE_COUNT
} WindowEventType;

typedef struct KeyEvent         { Key key; InputModifier mods;                      } KeyEvent;
typedef struct TextEvent        { Codepoint codepoint;                              } TextEvent;          
typedef struct MouseMoveEvent   { f32 x, y, dx, dy;                                 } MouseMoveEvent;
typedef struct MouseButtonEvent { MouseButton button; InputModifier mods; f32 x, y; } MouseButtonEvent;  
typedef struct ScrollEvent      { f32 dx, dy;                                       } ScrollEvent;
typedef struct ResizeEvent      { u32 w, h;                                         } ResizeEvent;          
typedef struct FileDropEvent    { u32 count; const String* paths;                   } FileDropEvent;
typedef struct ScaleEvent       { f32 sx, sy;                                       } ScaleEvent;     

typedef struct WindowEvent {
    WindowEventType type;
    u64 timestamp;
    union {
        KeyEvent key_event;           
        TextEvent text_event;           
        MouseMoveEvent mouse_move_event;
        MouseButtonEvent mouse_button_event;  
        ScrollEvent scroll_event;
        ResizeEvent resize_event;          
        FileDropEvent file_drop_event;
        ScaleEvent scale_event;     
    };
} WindowEvent;

typedef struct Mouse {
    f32 x, y;
    f32 dx, dy;
    f32 scroll_x, scroll_y;
    b8  is_inside;
    b8  pressed  [ MOUSE_BUTTON_COUNT ];
    b8  released [ MOUSE_BUTTON_COUNT ]; 
    b8  down     [ MOUSE_BUTTON_COUNT ];
} Mouse;

b8          win_init(u32 w, u32 h, const char* title);
void        win_shutdown(void);
b8          win_is_initialized(void);
void        win_poll_events(void);
void        win_wait_events(f32 timeout);
void        win_swap_buffers(void);
void        win_close(void);
void        win_cancel_close(void);
void        win_hide(void);
void        win_show(void);
void        win_focus(void);
b8          win_set_title(const char* title);
b8          win_set_title_str(String title);
void        win_set_vsync(b8 enabled);
void        win_set_min_size(u32 w, u32 h);
b8          win_should_close(void);
b8          win_size_changed(void);
b8          win_is_focused(void);
b8          win_is_minimized(void);
u32         win_width(void);
u32         win_height(void);
u32         win_framebuffer_w(void);
u32         win_framebuffer_h(void);
const char* win_title(void);
const Mouse* win_mouse(void);
b8          win_next_event(WindowEvent* out);
b8          win_key_pressed(Key key);
b8          win_key_released(Key key);
b8          win_key_down(Key key);
b8          win_key_up(Key key);
WindowErr   win_error(void);
const char* win_err_str(WindowErr err);

#define WINDOW_SUCCESS (win_error() == WINDOW_OK)
#define WINDOW_LAST_ERR_STR (win_err_str(win_error()))

