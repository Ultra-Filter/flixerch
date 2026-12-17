#include <dlib/utils/logger.h>
#include <dlib/platform/platform.h>
#include <stdarg.h>
#include <string.h>

#define ANSI_COLOR_RED "\033[0;31m"
#define ANSI_COLOR_GREEN "\033[0;32m"
#define ANSI_COLOR_YELLOW "\033[0;33m"
#define ANSI_COLOR_BLUE "\033[0;34m"
#define ANSI_COLOR_PURPLE "\033[0;35m"
#define ANSI_COLOR_CYAN "\033[0;36m"
#define ANSI_COLOR_WHITE "\033[0;37m"
#define ANSI_COLOR_RESET "\033[0m"

#define LOG_ERR_RET_IF(cond, err, ret_val) \
    do { if (cond) { thread_ctx.last_err = LOG_ERR_ ## err; return ret_val; } } while(0)
#define LOG_ERR_RETv_IF(cond, err) \
    do { if (cond) { thread_ctx.last_err = LOG_ERR_ ## err; return; } } while(0)
#define LOG_LEVEL_COLORED_LEVEL_STR(l) \
    (l) == LOG_LEVEL_TRACE ? ANSI_COLOR_BLUE   "TRACE"   ANSI_COLOR_RESET : \
    (l) == LOG_LEVEL_DEBUG ? ANSI_COLOR_CYAN   "DEBUG"   ANSI_COLOR_RESET : \
    (l) == LOG_LEVEL_INFO  ? ANSI_COLOR_GREEN  "INFO"    ANSI_COLOR_RESET : \
    (l) == LOG_LEVEL_WARN  ? ANSI_COLOR_YELLOW "WARNING" ANSI_COLOR_RESET : \
    (l) == LOG_LEVEL_ERR   ? ANSI_COLOR_PURPLE "ERROR"   ANSI_COLOR_RESET : \
    (l) == LOG_LEVEL_FATAL ? ANSI_COLOR_RED    "FATAL"   ANSI_COLOR_RESET : \
    "" 
#define LOG_LEVEL_LEVEL_STR(l) \
    (l) == LOG_LEVEL_TRACE ? "TRACE" : \
    (l) == LOG_LEVEL_DEBUG ? "DEBUG" : \
    (l) == LOG_LEVEL_INFO  ? "INFO" : \
    (l) == LOG_LEVEL_WARN  ? "WARNING" : \
    (l) == LOG_LEVEL_ERR   ? "ERROR" : \
    (l) == LOG_LEVEL_FATAL ? "FATAL" : \
    ""
#define LOG_LEVEL_IS_ERR(l) ((l) == LOG_LEVEL_ERR || (l) == LOG_LEVEL_FATAL)

static _Thread_local struct LogThreadContext {
    struct LogLine {
        char buffer [ LOG_LINE_MAX + 4 ];
        u32  used;
    } lines [ LOG_STREAM_COUNT ];
    char name [ LOG_THREAD_NAME_MAX + 1 ];
    b8 valid_name;
    LogErr last_err;
} thread_ctx;

static struct LogContext {
    LogConfig config;
    b8 is_color_supported;
    b8 file_initiated;
} ctx;

Path default_log_file_path = { .bytes = "", .len = 0 };

b8 log_init(const LogConfig *config)
{
    default_log_file_path = path_cstr("./logs/log.txt");
    ctx.config = config ? *config : LOG_DEFAULT_CONFIG;
    log_set_thread_name("Main-Thread");
    ctx.is_color_supported = plat_support_ansi_colors();
    // ...
    return true;
}

void log_shutdown(void)
{
}

void log_set_level(LogStream stream, LogLevel level)
{
    ctx.config.streams[ stream ].level = level;
}

LogLevel log_get_level(LogStream stream)
{
    if (stream < 0 || stream >= LOG_STREAM_COUNT)
    {
        thread_ctx.last_err = LOG_ERR_STREAM_DOES_NOT_EXIST;
        return LOG_LEVEL_OFF;
    }
    return ctx.config.streams[ stream ].level;
}

b8 log_would_log(LogLevel level)
{
    for (LogStream ls = 0; ls < LOG_STREAM_COUNT; ls++)
    {
        if (ctx.config.streams[ ls ].level <= level) return true;
    }
    return false;
}

void log_set_thread_name(const char *name)
{
    if (!name)
    {
        thread_ctx.last_err = LOG_ERR_NULL_THREAD_NAME;
        thread_ctx.valid_name = false;
        return;
    }
    
    u32 name_len = strlen(name);
    if (name_len > LOG_THREAD_NAME_MAX)
    {
        thread_ctx.last_err = LOG_ERR_THREAD_NAME_TOO_LONG;
        thread_ctx.valid_name = false;
        return;
    }

    memcpy(thread_ctx.name, name, name_len);
    thread_ctx.name[ name_len ] = '\0';
    thread_ctx.valid_name = true;

    return;
}

void log_write(LogLevel level, const char* file, u32 line, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);

    log_vwrite(level, file, line, fmt, args);

    va_end(args);
}

static inline b8 vtry_write_to_thread_buff(LogStream stream, const char* fmt, va_list args)
{
    if (stream >= LOG_STREAM_COUNT || !fmt) return false;

    LOG_ERR_RET_IF(thread_ctx.lines[ stream ].used >= LOG_LINE_MAX, THREAD_EXCEED_LINE_SIZE, false);

    i32 count = vsnprintf(
        thread_ctx.lines[ stream ].buffer + thread_ctx.lines[ stream ].used, 
        LOG_LINE_MAX - thread_ctx.lines[ stream ].used, 
        fmt,
        args
    );

    thread_ctx.lines[ stream ].used = MIN(thread_ctx.lines[ stream ].used + count, LOG_LINE_MAX);

    if (thread_ctx.lines[ stream ].used >= LOG_LINE_MAX)
    {
        thread_ctx.lines[ stream ].buffer[ LOG_LINE_MAX - 1 ] = '.';
        thread_ctx.lines[ stream ].buffer[ LOG_LINE_MAX + 0 ] = '.';
        thread_ctx.lines[ stream ].buffer[ LOG_LINE_MAX + 1 ] = '.';
        thread_ctx.lines[ stream ].buffer[ LOG_LINE_MAX + 2 ] = '\n';
        thread_ctx.lines[ stream ].buffer[ LOG_LINE_MAX + 3 ] = '\0';
        return false;
    }

    return true;
}

static inline b8 try_write_to_thread_buff(LogStream stream, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    b8 res = vtry_write_to_thread_buff(stream, fmt, args);
    va_end(args);
    return res; 
}

void log_vwrite(LogLevel level, const char *file, u32 line, const char *fmt, va_list args)
{
    LOG_ERR_RETv_IF(!fmt || !file, NULL_ARGUMENT);
    LOG_ERR_RETv_IF(level < 0 || level >= LOG_LEVEL_COUNT, LEVEL_DOES_NOT_EXIST);

    DateTime pdt = plat_datetime();
    
    for (LogStream ls = 0; ls < LOG_STREAM_COUNT; ls++)
    {
        if (ctx.config.streams[ ls ].level > level) continue;
        va_list args_cp;
        va_copy(args_cp, args);
        thread_ctx.lines[ls].used = 0;
        
        b8 OK = true;

        char tname [ LOG_THREAD_NAME_MAX ] = { 'U', 'n', 'k', 'n', 'o', 'w', 'n', ' ', 'T', 'h', 'r', 'e', 'a', 'd' , 0 };
        char dt [ 16 ] = { 0 };
        char src [ 512 ] = { 0 };
        const char* lvl = ctx.is_color_supported && ls == LOG_STREAM_CONSOLE ? 
            LOG_LEVEL_COLORED_LEVEL_STR(level) : LOG_LEVEL_LEVEL_STR(level);

        if (ctx.config.streams[ls].show_thread)
        {
            if (thread_ctx.valid_name)
            {
                memcpy(tname, thread_ctx.name, LOG_THREAD_NAME_MAX);
            }
        } 
        if (ctx.config.streams[ls].show_time)
        {
            i32 res = snprintf(dt, 16, "%02u:%02u:%02u:%03u", pdt.hour, pdt.minute, pdt.second, pdt.milisecond);
            assert(res <= 16);
        }
        if (ctx.config.streams[ls].show_source)
        {
            i32 res = snprintf(src, 512, "%s:%u", file, line);
            assert(res <= 512);
        }

        OK = try_write_to_thread_buff(ls, "[ (%s) %s %s %s ]: ", lvl, tname, dt, src);

        if(OK)
        {
            OK = vtry_write_to_thread_buff(ls, fmt, args_cp);
        }

        if (OK) try_write_to_thread_buff(ls, "\n");

        log_flush(ls, level);
        va_end(args_cp);
    }
}

void log_flush(LogStream stream, LogLevel level)
{
    switch (stream)
    {
        case LOG_STREAM_CONSOLE:
        {
            plat_console_write(thread_ctx.lines[ stream ].buffer, LOG_LEVEL_IS_ERR(level));
        }
        break;
        case LOG_STREAM_FILE:
        {
            String s = str_cstr(thread_ctx.lines[ stream ].buffer);
            // if append....
            b8 res   = plat_file_append(ctx.config.log_file_path, s);
            if (!res) {
                // ....
            }
        } 
        break;
        default:
            break;
    }

    thread_ctx.lines[ stream ].used = 0;
}

void log_begin_line(LogLevel level, const char *file, u32 line)
{
    LOG_ERR_RETv_IF(!file , NULL_ARGUMENT);
    LOG_ERR_RETv_IF(level < 0 || level >= LOG_LEVEL_COUNT, LEVEL_DOES_NOT_EXIST);

    DateTime pdt = plat_datetime();
    
    for (LogStream ls = 0; ls < LOG_STREAM_COUNT; ls++)
    {
        if (ctx.config.streams[ ls ].level > level) continue;

        thread_ctx.lines[ls].used = 0;

        static char tname [ LOG_THREAD_NAME_MAX ] = { 'U', 'n', 'k', 'n', 'o', 'w', 'n', ' ', 'T', 'h', 'r', 'e', 'a', 'd' , 0 };
        static char dt [ 16 ] = { 0 };
        static char src [ 512 ] = { 0 };
        const char* lvl = ctx.is_color_supported && ls == LOG_STREAM_CONSOLE ? 
            LOG_LEVEL_COLORED_LEVEL_STR(level) : LOG_LEVEL_LEVEL_STR(level);

        if (ctx.config.streams[ls].show_thread)
        {
            if (thread_ctx.valid_name)
            {
                memcpy(tname, thread_ctx.name, LOG_THREAD_NAME_MAX);
            }
        } 
        if (ctx.config.streams[ls].show_time)
        {
            i32 res = snprintf(dt, 16, "%02u:%02u:%02u:%03u", pdt.hour, pdt.minute, pdt.second, pdt.milisecond);
            assert(res <= 16);
        }
        if (ctx.config.streams[ls].show_source)
        {
            i32 res = snprintf(src, 512, "%s:%u", file, line);
            assert(res <= 512);
        }

        try_write_to_thread_buff(ls, "[ (%s) %s %s %s ]\n", lvl, tname, dt, src);
    }
}

void log_append_to_line(LogLevel level, const char *fmt, ...)
{
    LOG_ERR_RETv_IF(!fmt , NULL_ARGUMENT);
    LOG_ERR_RETv_IF(level < 0 || level >= LOG_LEVEL_COUNT, LEVEL_DOES_NOT_EXIST);
    
    for (LogStream ls = 0; ls < LOG_STREAM_COUNT; ls++)
    {
        if (ctx.config.streams[ ls ].level > level) continue;
        va_list args;
        va_start(args, fmt);
        vtry_write_to_thread_buff(ls, fmt, args);
        try_write_to_thread_buff(ls, "\n");
        va_end(args);
    }
}

void log_end_line(LogLevel level)
{
    for (LogStream ls = 0; ls < LOG_STREAM_COUNT; ls++)
    {
        if (ctx.config.streams[ ls ].level > level) continue;
        log_flush(ls, level);
    }
}

const char *log_level_str(LogLevel level)
{
    static const char* log_levels_strs [ LOG_LEVEL_COUNT ] = {
        [ LOG_LEVEL_TRACE ] = "LOG LEVEL TRACE",
        [ LOG_LEVEL_DEBUG ] = "LOG LEVEL DEBUG",
        [ LOG_LEVEL_INFO ]  = "LOG LEVEL INFO",
        [ LOG_LEVEL_WARN ]  = "LOG LEVEL WARN",
        [ LOG_LEVEL_ERR ]   = "LOG LEVEL ERR",
        [ LOG_LEVEL_FATAL ] = "LOG LEVEL FATAL",
        [ LOG_LEVEL_OFF ]   = "LOG LEVEL OFF"
    };

    if (level >= 0 && level < LOG_LEVEL_COUNT)
        return log_levels_strs[ level ];
    thread_ctx.last_err = LOG_ERR_LEVEL_DOES_NOT_EXIST;
    return "Level Unknown";
}

LogErr log_error(void)
{
    return thread_ctx.last_err;
}

const char *log_err_str(LogErr err)
{
    static const char* log_err_strings [ LOG_ERR_COUNT ] = {
        [ LOG_ERR_NO_ERROR ] = "No Error",
        [ LOG_ERR_STREAM_DOES_NOT_EXIST ] = "Invalid Stream, Stream does not exist",
        [ LOG_ERR_LEVEL_DOES_NOT_EXIST ] = "Invalid Level, Level does not exist",
        [ LOG_ERR_NULL_THREAD_NAME ] = "Set thread name with NULL string",
        [ LOG_ERR_THREAD_EXCEED_LINE_SIZE ] = "Thread Log Line was too big, Exceeds max size (see LOG_LINE_MAX)",
        [ LOG_ERR_NULL_ARGUMENT ] = "Invalid NULL argument",
        [ LOG_ERR_THREAD_NAME_TOO_LONG ] = "Thread name is too long"
    };

    if (err >= 0 && err < LOG_ERR_COUNT) return log_err_strings[ err ];
    else return "Error Unknown";
}
