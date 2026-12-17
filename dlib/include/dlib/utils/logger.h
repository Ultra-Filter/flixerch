#pragma once

#include <dlib/def.h>
#include <dlib/utils/path.h>
#include <stdlib.h>

#define LOG_LINE_MAX 2048
#define LOG_THREAD_NAME_MAX 16

typedef enum LogLevel {
    LOG_LEVEL_TRACE,
    LOG_LEVEL_DEBUG,
    LOG_LEVEL_INFO,
    LOG_LEVEL_WARN,
    LOG_LEVEL_ERR,
    LOG_LEVEL_FATAL,
    LOG_LEVEL_OFF,
    LOG_LEVEL_COUNT
} LogLevel;

typedef enum LogStream {
    LOG_STREAM_CONSOLE,
    LOG_STREAM_FILE,
    LOG_STREAM_COUNT
} LogStream;

typedef enum LogFileMode {
    LOG_FILE_MODE_NEW,
    LOG_FILE_MODE_OVERRIDE,
    LOG_FILE_MODE_APPEND,
    LOG_FILE_MODE_COUNT
} LogFileMode;

typedef enum LogErr {
    LOG_ERR_NO_ERROR,
    LOG_ERR_STREAM_DOES_NOT_EXIST,
    LOG_ERR_LEVEL_DOES_NOT_EXIST,
    LOG_ERR_NULL_THREAD_NAME,
    LOG_ERR_THREAD_EXCEED_LINE_SIZE,
    LOG_ERR_NULL_ARGUMENT,
    LOG_ERR_THREAD_NAME_TOO_LONG,
    LOG_ERR_COUNT
} LogErr;

#define LOG_OK LOG_ERR_NO_ERROR

typedef struct LogConfig {
    struct LogStreamConfig {
        LogLevel level;
        b8 show_time;
        b8 show_thread;
        b8 show_source;
    } streams[ LOG_STREAM_COUNT ];
    LogFileMode file_mode; // relevant to log stream file only.
    const Path* log_file_path;
} LogConfig;

#ifndef LOG_MIN_LEVEL
#   if defined(_DEBUG)
#       define LOG_MIN_LEVEL LOG_LEVEL_TRACE
#   else
#       define LOG_MIN_LEVEL LOG_LEVEL_ERR
#   endif
#endif

b8          log_init(const LogConfig* config);
void        log_shutdown(void);

void        log_set_level(LogStream stream, LogLevel level);
LogLevel    log_get_level(LogStream stream);
b8          log_would_log(LogLevel level);
void        log_set_thread_name(const char* name);

void        log_write(LogLevel level, const char* file, u32 line, const char* fmt, ...) PRINTF_CHECK(4, 5);
void        log_vwrite(LogLevel level, const char* file, u32 line, const char* fmt, va_list args);
void        log_flush(LogStream stream, LogLevel level);

void        log_begin_line(LogLevel level, const char* file, u32 line);
void        log_append_to_line(LogLevel level, const char* fmt, ...);
void        log_end_line(LogLevel level);

#define LOG_BEGIN_INFO_SCOPE()   log_begin_line(LOG_LEVEL_INFO, __FILE__, __LINE__)
#define LOG_PUSH_INFO_SCOPE(...) log_append_to_line(LOG_LEVEL_INFO, __VA_ARGS__)
#define LOG_END_INFO_SCOPE()  log_end_line(LOG_LEVEL_INFO)


#define LOG_IMPL(level, ...)                                    \
    do {                                                        \
        if ((level) >= LOG_MIN_LEVEL && log_would_log(level))   \
            log_write((level), __FILE__, __LINE__, __VA_ARGS__);\
    } while (0)

#define LOG_TRACE(...) LOG_IMPL(LOG_LEVEL_TRACE, __VA_ARGS__)
#define LOG_DEBUG(...) LOG_IMPL(LOG_LEVEL_DEBUG, __VA_ARGS__)
#define LOG_INFO(...)  LOG_IMPL(LOG_LEVEL_INFO,  __VA_ARGS__)
#define LOG_WARN(...)  LOG_IMPL(LOG_LEVEL_WARN,  __VA_ARGS__)
#define LOG_ERR(...)   LOG_IMPL(LOG_LEVEL_ERR,   __VA_ARGS__)
#define LOG_FATAL(...)  \
    do {                                        \
        LOG_IMPL(LOG_LEVEL_FATAL, __VA_ARGS__); \
        log_shutdown();                         \
        exit(1);                                \
    } while (0) 

extern Path default_log_file_path; 

#define LOG_DEFAULT_CONFIG \
    (LogConfig){                                \
        .streams[ LOG_STREAM_CONSOLE ] = {      \
            .level       = LOG_LEVEL_INFO,      \
            .show_source = true,                \
            .show_thread = true,                \
            .show_time   = true,                \
        },                                      \
        .streams[ LOG_STREAM_FILE ] = {         \
            .level       = LOG_MIN_LEVEL,       \
            .show_source = true,                \
            .show_thread = true,                \
            .show_time   = true,                \
        },                                      \
        .file_mode   = LOG_FILE_MODE_NEW,       \
        .log_file_path = &default_log_file_path \
    }

const char* log_level_str(LogLevel level);

LogErr      log_error(void);
const char* log_err_str(LogErr err);

#define LOG_SUCCESS (log_error() == LOG_OK)
#define LOG_LAST_ERR_STR log_err_str(log_error())
