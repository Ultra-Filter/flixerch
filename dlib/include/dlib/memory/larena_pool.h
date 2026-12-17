#pragma once

#include <dlib/def.h>
#include <dlib/memory/larena.h>

#define LARENA_POOL_RESERVE_SIZE GB(1)
#define LARENA_POOL_INIT_COMMIT_SIZE KB(64)
#define LARENA_POOL_ARENA_COUNT_MAX 8

typedef enum LinearArenaPoolErr {
    LARENA_POOL_ERR_NO_ERROR,
    LARENA_POOL_ERR_TOO_MANY_ARENAS,
    LARENA_POOL_ERR_OUT_OF_ARENAS,
    LARENA_POOL_ERR_LARENA_FAILED,
    LARENA_POOL_ERR_NULL_POOL,
    LARENA_POOL_ERR_NULL_ARENA,
    LARENA_POOL_ERR_ARENA_NOT_IN_POOL,
    LARENA_POOL_ERR_COUNT
} LinearArenaPoolErr;

#define LARENA_POOL_OK LARENA_POOL_ERR_NO_ERROR

typedef struct LinearArenaPoolImpl {
    u8 arenas_count;
    struct LinearArenaPoolArena {
        b8 used;
        LinearArena arena;
    } arenas [ LARENA_POOL_ARENA_COUNT_MAX ];
} LinearArenaPoolImpl, *LinearArenaPool;

LinearArenaPool larena_pool_create(LinearArena base, u8 arenas_count);
LinearArena     larena_pool_get(LinearArenaPool pool);
void            larena_pool_release(LinearArenaPool pool, LinearArena* arena);
void            larena_pool_destory(LinearArenaPool * pool);

LinearArenaPoolErr  larena_pool_error(void);
const char *        larena_pool_err_str(LinearArenaPoolErr err);

#define LARENA_POOL_SUCCESS (larena_pool_error() == LARENA_POOL_OK)
#define LARENA_POOL_LAST_ERR_STR larena_pool_err_str(larena_pool_error())
