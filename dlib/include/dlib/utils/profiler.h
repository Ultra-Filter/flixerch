#pragma once

#include <dlib/memory/larena.h>
#include <dlib/containers/htable.h>
#include <dlib/def.h>

#define PROFILER_DEFAULT_ARENA_CAPACITY KB(64)
#define PROFILER_MAX_TREES_COUNT 64
#define PROFILER_BEGIN(prof, name) profiler_zone_begin(prof, name, __func__, __FILE__, __LINE__)
#define PROFILER_END(prof) profiler_zone_end(prof)
#define PROFILER_MAX_NAME_LEN 32

#define PROFILER_ZONE_PRINT_FMT \
    "%*s Zone Name: %s, Location: %s:%u In Function: %s\n" \
    "%*s ----------------------------------------------------\n" \
    "%*s - Avarage Time:   %f\n" \
    "%*s - Max Time:       %f\n" \
    "%*s - Min Time:       %f\n" \
    "%*s - Total Time:     %f\n" \
    "%*s - Times Executed: %llu\n"

#define PROFILER_ZONE_ARG(pz, indent) \
    (i32)indent, "", (pz).name, (pz).file, (pz).line, (pz).func, \
    (i32)indent, "", \
    (i32)indent, "", ((pz).times_executed == 0) ? 0 : \
                    (f64)((pz).total_time / (f64)(pz).times_executed) / plat_time_freq(), \
    (i32)indent, "", (f64)((pz).max_time) / plat_time_freq(), \
    (i32)indent, "", (f64)((pz).min_time) / plat_time_freq(), \
    (i32)indent, "", (f64)((pz).total_time) / plat_time_freq(), \
    (i32)indent, "", ((pz).times_executed)

#define PROFILER_UZONE_PRINT_FMT \
    "%*s Zone Name: %s, Location: %s:%u In Function: %s\n" \
    "%*s ----------------------------------------------------\n" \
    "%*s - Time:   %f\n" 

#define PROFILER_UZONE_ARG(pz, indent) \
    (i32)indent, "", (pz).name, (pz).file, (pz).line, (pz).func, \
    (i32)indent, "", \
    (i32)indent, "", (f64)((pz).max_time) / plat_time_freq()

typedef enum ProfilerErr {
    PROFILER_ERR_NO_ERROR,
    PROFILER_ERR_ARENA_CAPACITY_TOO_LITTLE,
    PROFILER_ERR_NULL_PROFILER,
    PROFILER_ERR_TOO_MANY_ZONES_TREES,
    PROFILER_ERR_TOO_MANY_END_ZONE,
    PROFILER_ERR_COUNT
} ProfilerErr;

#define PROFILER_OK PROFILER_ERR_NO_ERROR

typedef struct ProfilerZone {
    u64 total_time;
    u64 times_executed;
    u64 time_start;
    u64 time_end;
    u64 max_time;
    u64 min_time;
    const char* name;
    const char* func;
    const char* file;
    struct ProfilerZone* parent;  
    struct ProfilerZone* child;  
    struct ProfilerZone* last_child;  
    struct ProfilerZone* sibling;  
    u32 line;
} ProfilerZone;

typedef struct ProfilerImpl {
    LinearArena arena;
    HashTable zones_table;
    ProfilerZone * current;
    ProfilerZone * trees [ PROFILER_MAX_TREES_COUNT ];
    u32 trees_count;
    b8 own_arena;
} ProfilerImpl, * Profiler;

Profiler profiler_create(u64 arena_capacity, LinearArena arena);
void     profiler_destroy(Profiler* prof);
void     profiler_summary(Profiler prof);
void     profiler_zone_begin(Profiler prof, const char* zone_name, const char* func_name, const char* file_name, u32 line);
void     profiler_zone_end(Profiler prof);

#define profiler_summary_and_destroy(prof) \
    do { profiler_summary(*(prof)); profiler_destroy((prof)); } while(0)

ProfilerErr profiler_error(void);
const char* profiler_err_str(ProfilerErr err);

#define PROFILER_SUCCESS (profiler_error() == PROFILER_OK)
#define PROFILER_LAST_ERR_STR profiler_err_str(profiler_error())
