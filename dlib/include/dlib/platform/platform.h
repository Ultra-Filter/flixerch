#pragma once

#include <dlib/def.h>
#include <dlib/utils/path.h>

typedef enum PlatformErr {
    PLAT_ERR_NO_ERR,
    PLAT_ERR_NULL_ARENA,
    PLAT_ERR_NULL_PATH,
    PLAT_ERR_FILE_NOT_FOUND,
    PLAT_ERR_UNKNOWN,
    PLAT_ERR_COUNT
} PlatformErr;

#define PLAT_OK PLAT_ERR_NO_ERR

typedef struct DateTime {
    u8 month, day, hour, minute, second;
    u32 milisecond, year;
} DateTime;

typedef struct PlatformData {
    u32 cores_count;
    u64 mem_page_size;
    b8  console_ansi_supported;
} PlatformData;

typedef struct PlatformStats {
    u64 total_reserved_mem;
    u64 total_commit_mem;
    u32 total_reserve_times;
    u32 total_free_times;
} PlatformStats;

PlatformStats plat_stats(void);
PlatformData  plat_data(void);
DateTime      plat_datetime(void);

u32    plat_num_cores(void);
u64    plat_page_size(void);
u64    plat_time_ticks(void);
u64    plat_time_freq(void);

void   plat_console_write(const char* msg, b8 err);
b8     plat_support_ansi_colors(void);

void   plat_init(void);

// Memory
void * plat_mem_reserve(u64 reserve_size);
void   plat_mem_free(void* reserved);
b8     plat_mem_commit(void* b, u64 commit_size);
b8     plat_mem_decommit(void* b, u64 decommit_size);

// Files
String  plat_file_read(const Path* file_path, LinearArena arena);
u64     plat_file_size(const Path* file_path);
b8      plat_file_create(const Path* file_path);
b8      plat_file_exist(const Path* file_path);
b8      plat_file_write(const Path* file_path, String data);
b8      plat_file_append(const Path* file_path, String data);
b8      plat_file_rename(const Path* file_path, String new_file_name);
b8      plat_file_move(const Path* from, const Path* to);

// Directories
b8 plat_dir_exist(const Path* dir_path);
b8 plat_dir_create(const Path* dir_path);
b8 plat_dir_list(const Path* dir_path, LinearArena arena, Path** paths, u32 count);
b8 plat_dir_rename(const Path* dir_path, String new_dir_name);

PlatformErr plat_error(void);
const char* plat_err_str(PlatformErr err);
b8          plat_OS_error(char* buffer, u64 buff_size);

#define PLAT_SUCCESS (plat_error() == PLAT_OK)
#define PLAT_ERR_STR plat_err_str(plat_error())
