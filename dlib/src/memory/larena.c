#include <dlib/memory/larena.h>
#include <dlib/platform/platform.h>
#include <dlib/utils/logger.h>

#include <string.h>

#define LARENA_MEM_COMMIT_SIZE KB(64)
#define LARENA_INVALID_VALUE (LinearArena)NULL
#define LARENA_AT(a, i) (((u8*)(a)) + (i))

#define LA_ERR_RET_IF(cond, err, ret_val) \
    do { if ((cond)) { last_err = LARENA_ERR_ ## err; LOG_DEBUG("(LinearArena) %s", LARENA_LAST_ERR_STR); UNREACHABLE(); return ret_val; } } while (0)
#define LA_ERR_RETv_IF(cond, err) \
    do { if ((cond)) { last_err = LARENA_ERR_ ## err; LOG_DEBUG("(LinearArena) %s", LARENA_LAST_ERR_STR); UNREACHABLE(); return; } } while (0)
#define LA_ERR_RESET() \
    do { last_err = LARENA_OK; } while(0)

static _Thread_local LinearArenaErr last_err = LARENA_OK;

const char* larena_err_str(LinearArenaErr err)
{
    static const char* LARENA_ERR_STRINGS[LARENA_ERR_COUNT] = {
        [LARENA_ERR_NO_ERROR]                    = "No error",
        [LARENA_ERR_COMMIT_EXCEEDS_RESERVED]     = "Commit size exceeds reserved memory",
        [LARENA_ERR_OS_FAILED_COMMIT]            = "Operating system failed to commit memory",
        [LARENA_ERR_OS_FAILED_RESERVE]           = "Operating system failed to reserve memory",
        [LARENA_ERR_OS_FAILED_RELEASE]           = "Operating system failed to release memory",
        [LARENA_ERR_CREATE_ZERO_RESERVE]         = "Cannot create LinearArena with zero reserved memory",
        [LARENA_ERR_CREATE_OUT_NULL]             = "Cannot create LinearArena with out argument NULL",
        [LARENA_ERR_NULL_ARENA]                  = "LinearArena argument is NULL",
        [LARENA_ERR_NULL_ARENA_PTR]              = "LinearArena pointer argument is NULL",
        [LARENA_ERR_ALIGNMENT_NOT_POWER_OF_2]    = "Alignment must be a power of 2",
        [LARENA_ERR_PUSH_OVERFLOW]               = "LinearArena push causes integer overflow",
        [LARENA_ERR_PUSH_OUT_OF_RESERVED_MEMORY] = "LinearArena push exceeds reserved memory",
        [LARENA_ERR_RESIZE_ZERO_SIZE]            = "Cannot resize LinearArena to zero",
        [LARENA_ERR_REWIND_BELOW_MINIMUM]        = "Cannot rewind LinearArena below its minimum position"
    };
    if (err < LARENA_ERR_COUNT && err >= 0)
        return LARENA_ERR_STRINGS[ err ];
    else return "Linear Arena Error Unknown";
}

static inline void larena_commit(LinearArena arena, u64 commit_size)
{
    LA_ERR_RESET();
    ASSERT(arena->commited + commit_size <= arena->reserved, "Commit Exceeds Reserve. FATAL");
    if (arena->commited + commit_size > arena->reserved)
    {
        LOG_FATAL(
            "Commit Exceeds Reserve. FATAL (Reserved: %llu, Commited: %llu, Requested: %llu)", 
            arena->reserved, 
            arena->commited, 
            commit_size
        );
    }

    commit_size = align_up(commit_size, LARENA_MEM_COMMIT_SIZE);

    b8 succ = plat_mem_commit(LARENA_AT(arena, arena->commited), commit_size);

    if(!succ)
    {
        LOG_FATAL("(LinearArena) Operating-System Commit Error.");
    }

    arena->commited += commit_size;
}

LinearArena larena_create(u64 reserve, u64 initial_commit)
{
    LA_ERR_RESET();
    assert(reserve != 0 && initial_commit < reserve);
    LA_ERR_RET_IF(reserve == 0, CREATE_ZERO_RESERVE, LARENA_INVALID_VALUE);

    reserve = align_up(reserve, LARENA_MEM_COMMIT_SIZE);

    void * block = plat_mem_reserve(reserve);

    if(!block)
    {
        last_err = LARENA_ERR_OS_FAILED_RESERVE;
        LOG_FATAL("(LinearArena) Operating-System Reserve Error.");
    }

    u64 to_commit = MAX(LARENA_MEM_COMMIT_SIZE, align_up(initial_commit, LARENA_MEM_COMMIT_SIZE));
    plat_mem_commit(block, to_commit);

    LinearArena arena = (LinearArena)block;

    arena->commited = to_commit;
    arena->reserved = reserve;
    arena->used     = sizeof((*arena));

    return arena;
}

void* larena_push(LinearArena a, u64 size, u64 align)
{
    LA_ERR_RESET();
    LA_ERR_RET_IF(!a, NULL_ARENA, NULL);
    LA_ERR_RET_IF(align == 0 || (align & (align - 1)) != 0, ALIGNMENT_NOT_POWER_OF_2, NULL);

    u64 start = align_up(a->used, align);
    u64 end = start + size;

    LA_ERR_RET_IF(start > UINT64_MAX - size || end <= start, PUSH_OVERFLOW, NULL);
    LA_ERR_RET_IF(end > a->reserved, PUSH_OUT_OF_RESERVED_MEMORY, NULL);

    if (end > a->commited)
    {
        u64 needed = end - a->commited;
        larena_commit(a, needed); 
    }

    a->used = end;

    return LARENA_AT(a, start);
}

void* larena_push_zero(LinearArena a, u64 size, u64 align)
{
    LA_ERR_RESET();
    LA_ERR_RET_IF(!a, NULL_ARENA, NULL);
    LA_ERR_RET_IF(align == 0 || (align & (align - 1)) != 0, ALIGNMENT_NOT_POWER_OF_2, NULL);

    void * block = larena_push(a, size, align);
    memset(block, 0, size);

    return block;
}

void* larena_resize(LinearArena a, void *block, u64 old_size, u64 new_size, u64 align)
{
    LA_ERR_RESET();
    LA_ERR_RET_IF(!a, NULL_ARENA, NULL);
    LA_ERR_RET_IF(align == 0 || (align & (align - 1)) != 0, ALIGNMENT_NOT_POWER_OF_2, NULL);
    // LA_ERR_RET_IF(new_size == 0, RESIZE_ZERO_SIZE, NULL); silent error no free in linear arena anyway
    if (new_size == 0) return NULL; 

    if(!block || !old_size) return larena_push(a, new_size, align);

    if ((u8*)block + old_size == (u8*)a + a->used)
    {
        i64 off = (i64)new_size - (i64)old_size;

        if (a->used + off > a->commited)
        {
            u64 to_commit = off;
            larena_commit(a, to_commit);
        }

        a->used += off;

        return block;
    }

    void * new_block = larena_push(a, new_size, align);

    u64 size = MIN(new_size, old_size);
    memcpy(new_block, block, size);

    return new_block;
}

void larena_rewind(LinearArena a, u64 rewind_where)
{
    LA_ERR_RESET();
    LA_ERR_RETv_IF(!a, NULL_ARENA);
    LA_ERR_RETv_IF(rewind_where < LARENA_REWIND_MIN, REWIND_BELOW_MINIMUM);

    a->used = rewind_where;
}

void larena_reset(LinearArena a)
{
    LA_ERR_RESET();
    LA_ERR_RETv_IF(!a, NULL_ARENA);

    a->used = sizeof(*a);
}

void larena_shrink(LinearArena la, u64 shrink_where) 
{
    LA_ERR_RESET();
    LA_ERR_RETv_IF(!la, NULL_ARENA);

    u64 shrink = MAX(shrink_where, KB(64));
    if (shrink >= la->commited) return; // silence error

    assert(plat_mem_decommit(la + shrink, la->commited - shrink));
}

void larena_destroy(LinearArena* a)
{
    LA_ERR_RESET();
    LA_ERR_RETv_IF(!a, NULL_ARENA_PTR);
    LA_ERR_RETv_IF(!(*a), NULL_ARENA);

    plat_mem_free((*a));
    *a = NULL;
}

LinearArenaErr larena_error(void)
{
    return last_err;
}
