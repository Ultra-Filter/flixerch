#pragma once

#include <dlib/def.h>
#include <dlib/utils/str.h>
#include <dlib/memory/larena.h>

#define PATH_MAX_SIZE 512
#define PATH_EMPTY (Path){ .bytes = "", .len = 0 }

typedef enum PathErr {
    PATH_ERR_NO_ERROR,
    PATH_ERR_NULL_PATH,
    PATH_ERR_NULL_ARENA,
    PATH_ERR_ARENA_FAILED,
    PATH_ERR_NULL_ARG,
    PATH_ERR_PATH_TOO_LONG,
    PATH_ERR_PATH_INVALID,
    PATH_ERR_COUNT
} PathErr;

#define PATH_OK PATH_ERR_NO_ERROR

typedef struct Path {
    u32 len;
    char bytes[ PATH_MAX_SIZE + 1 ];
} Path;

Path * path_alloc_copy(LinearArena arena, const Path* p);
Path   path_str(String s);
Path   path_cstr(const char* cstr);
Path   path_chars(const char chars[], u32 count);
Path   path_join(Path* base, String rel);
Path   path_parent(Path* p);
Path   path_with_extention(Path* p, String ext); // No dot in the ext
String path_to_str(const Path* p);
String path_filename(const Path* p);
String path_filename_no_extention(const Path* p);
String path_extention(const Path* p);
b8     path_is_absolute(const Path* p);
b8     path_is_inside(const Path* base, const Path* rel);
b8     path_eq(const Path* p1, const Path* p2);
u64    path_hash(const Path* p);
u64    path_hash_update(u64 hash, const Path* p);

PathErr path_error(void);
const char* path_err_str(PathErr err);

#define PATH_SUCCESS (path_error() == PATH_OK)
#define PATH_LAST_ERR_STR path_err_str(path_error())

