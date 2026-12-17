#include <dlib/memory/larena_pool.h>
#include <dlib/def.h>
#include <dlib/utils/logger.h>

#define LARENA_POOL_RET_IF(cond, err, ret_val) \
    do { \
        if(cond) { \
            last_err = LARENA_POOL_ERR_ ## err; \
            LOG_DEBUG("(LinearArenaPool) %s", LARENA_POOL_LAST_ERR_STR); \
            UNREACHABLE(); \
            return ret_val; \
        } \
    } while(0)

    #define LARENA_POOL_RETv_IF(cond, err) \
    do { \
        if(cond) { \
            last_err = LARENA_POOL_ERR_ ## err; \
            LOG_DEBUG("(LinearArenaPool) %s", LARENA_POOL_LAST_ERR_STR); \
            UNREACHABLE(); \
            return ; \
        } \
    } while(0)


static _Thread_local LinearArenaPoolErr last_err = LARENA_POOL_OK;

LinearArenaPool larena_pool_create(LinearArena base, u8 arenas_count)
{
    last_err = LARENA_POOL_OK;

    if (arenas_count > LARENA_POOL_ARENA_COUNT_MAX)
    {
        last_err = LARENA_POOL_ERR_TOO_MANY_ARENAS;
        arenas_count = LARENA_POOL_ARENA_COUNT_MAX;
    }

    LinearArenaPool pool = larena_push_struct(base, LinearArenaPoolImpl);

    pool->arenas_count = arenas_count;

    for (u8 i = 0; i < arenas_count; i++)
    {
        LinearArena arena = larena_create(LARENA_POOL_RESERVE_SIZE, LARENA_POOL_INIT_COMMIT_SIZE);

        pool->arenas[ i ].used  = false;
        pool->arenas[ i ].arena = arena;
    }

    return pool;
}

LinearArena larena_pool_get(LinearArenaPool pool)
{
    last_err = LARENA_POOL_OK;
    LARENA_POOL_RET_IF(!pool, NULL_POOL, NULL);

    for (u8 i = 0; i < pool->arenas_count; i++)
    {
        if (!pool->arenas[ i ].used)
        {
            pool->arenas[ i ].used = true;
            return pool->arenas[ i ].arena;
        }
    }

    LARENA_POOL_RET_IF(true, OUT_OF_ARENAS, NULL);
}

void larena_pool_release(LinearArenaPool pool, LinearArena* _arena)
{
    last_err = LARENA_POOL_OK;
    LARENA_POOL_RETv_IF(!pool, NULL_POOL);
    LARENA_POOL_RETv_IF(!_arena || !(*_arena), NULL_ARENA);

    LinearArena arena = *_arena;

    for (u8 i = 0; i < pool->arenas_count; i++)
    {
        if (pool->arenas[ i ].arena == arena)
        {
            pool->arenas[ i ].used = false;
            larena_reset(pool->arenas[ i ].arena);
            *_arena = NULL;
            return;
        }
    }

    LARENA_POOL_RETv_IF(true, ARENA_NOT_IN_POOL);
}

void larena_pool_destory(LinearArenaPool *pool)
{
    last_err = LARENA_POOL_OK;

    LARENA_POOL_RETv_IF(!pool || !(*pool), NULL_POOL);

    LinearArenaPool p = *pool;

    for (u8 i = 0; i < p->arenas_count; i++)
    {
        if (p->arenas[ i ].arena)
        {
            larena_destroy(&p->arenas[ i ].arena);
        }
    }

    p->arenas_count = 0;
    *pool = NULL;
}

LinearArenaPoolErr larena_pool_error(void)
{
    return last_err;
}

const char *larena_pool_err_str(LinearArenaPoolErr err)
{
    static const char* err_strings [ LARENA_POOL_ERR_COUNT ] = {
        [ LARENA_POOL_ERR_NO_ERROR ]          = "No Error",
        [ LARENA_POOL_ERR_TOO_MANY_ARENAS ]   = "Too Many Arena Requested To Create. (See LARENA_POOL_ARENA_COUNT_MAX)",
        [ LARENA_POOL_ERR_OUT_OF_ARENAS ]     = "Too Many Arena Reqested To Use.",
        [ LARENA_POOL_ERR_LARENA_FAILED ]     = "Linear Arena internal error (See LAREAN_LAST_ERR_STR)",
        [ LARENA_POOL_ERR_NULL_POOL ]         = "NULL Pool Argument",
        [ LARENA_POOL_ERR_NULL_ARENA ]        = "NULL Arena Argument",
        [ LARENA_POOL_ERR_ARENA_NOT_IN_POOL ] = "Arena Argument Does Not Belong To This Pool",
    };

    if (err >= 0 && err < LARENA_POOL_ERR_COUNT)
        return err_strings[ err ];
    return "Unknown Error";
}

