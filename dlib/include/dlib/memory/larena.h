#pragma once

#include <dlib/def.h>
/*
    Linear Arena Can't Fail, It Can Crush.
*/
typedef struct LinearArenaImpl {
    u64 reserved, commited, used;
} LinearArenaImpl, * LinearArena;

typedef enum LinearArenaErr {
    LARENA_ERR_NO_ERROR = 0,
    LARENA_ERR_COMMIT_EXCEEDS_RESERVED,
    LARENA_ERR_OS_FAILED_COMMIT,
    LARENA_ERR_OS_FAILED_RESERVE,
    LARENA_ERR_OS_FAILED_RELEASE,
    LARENA_ERR_CREATE_ZERO_RESERVE,
    LARENA_ERR_CREATE_OUT_NULL,
    LARENA_ERR_NULL_ARENA,
    LARENA_ERR_NULL_ARENA_PTR,
    LARENA_ERR_ARG_OUT_NULL,
    LARENA_ERR_ALIGNMENT_NOT_POWER_OF_2,
    LARENA_ERR_PUSH_OVERFLOW,
    LARENA_ERR_PUSH_OUT_OF_RESERVED_MEMORY,
    LARENA_ERR_RESIZE_ZERO_SIZE,
    LARENA_ERR_REWIND_BELOW_MINIMUM,
    LARENA_ERR_COUNT
} LinearArenaErr;

#define LARENA_OK LARENA_ERR_NO_ERROR

LinearArena    larena_create(u64 reserve, u64 initial_commit);
void           larena_destroy(LinearArena* a);
void           larena_reset(LinearArena a);
void*          larena_push(LinearArena a, u64 size, u64 align);
void*          larena_push_zero(LinearArena a, u64 size, u64 align);
void           larena_rewind(LinearArena a, u64 rewind_where);
void*          larena_resize(LinearArena a, void* block, u64 old_size, u64 new_size, u64 align);
LinearArenaErr larena_error(void);
const char*    larena_err_str(LinearArenaErr err);
void           larena_shrink(LinearArena la, u64 shrink_where);

#define LARENA_SUCCESS (larena_error() == LARENA_OK)
#define LARENA_LAST_ERR_STR  (larena_err_str(larena_error()))
#define larena_push_struct(a, T) (T*)larena_push_zero(a, sizeof(T), _Alignof(T))
#define larena_push_arr(a, T, n) (T*)larena_push_zero(a, sizeof(T) * (n), _Alignof(T))
#define larena_resize_arr(a, arr, T, old_n, new_n) \
    (T*)larena_resize(a, arr, sizeof(T) * (old_n), sizeof(T) * (new_n), _Alignof(T))
#define LARENA_REWIND_MIN (sizeof(LinearArenaImpl))
