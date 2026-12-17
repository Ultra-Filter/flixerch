#include <dlib/utils/profiler.h>
#include <dlib/platform/platform.h>
#include <dlib/utils/logger.h>
#include <dlib/memory/larena.h>

#define PROFILER_PRINT_TAB_SIZE 4
#define PROFILER_INITIAL_COMMIT KB(64)
#define PROFILER_MINIMUM_RESERVE_CAPACITY KB(256)
#define PROFILER_INIT_BUCKET_COUNT 64
#define PROFILER_ERR_RESET last_err = PROFILER_OK

static _Thread_local ProfilerErr last_err = PROFILER_OK;

Profiler profiler_create(u64 arena_capacity, LinearArena arena)
{
    PROFILER_ERR_RESET;

    Profiler prof = NULL;
    if (arena_capacity < PROFILER_MINIMUM_RESERVE_CAPACITY)
    {
        last_err = PROFILER_ERR_ARENA_CAPACITY_TOO_LITTLE;
        arena_capacity = PROFILER_MINIMUM_RESERVE_CAPACITY;
    }

    b8 arena_owned = arena == NULL;

    if (arena_owned)
    {
        arena = larena_create(arena_capacity, PROFILER_INITIAL_COMMIT);
    }

    prof = larena_push_struct(arena, ProfilerImpl);
    prof->arena       = arena;
    prof->current     = NULL;
    prof->own_arena   = arena_owned;
    prof->trees_count = 0;
    prof->zones_table = ht_create(PROFILER_INIT_BUCKET_COUNT, sizeof(ProfilerZone*), PROFILER_MAX_NAME_LEN);

    return prof;
}

void profiler_destroy(Profiler* prof)
{
    PROFILER_ERR_RESET;
    if (!prof || !(*prof))
    {
        last_err = PROFILER_ERR_NULL_PROFILER;
        return;
    }

    ht_destroy(&(*prof)->zones_table);
    LinearArena la = (*prof)->arena;
    larena_destroy(&la);
    *prof = NULL;
}

static void PROFILER_SUMMERY_TREE(ProfilerZone* root, u32 indent)
{
    if (!root) return;

    if (root->times_executed > 1)
    {
        LOG_PUSH_INFO_SCOPE(PROFILER_ZONE_PRINT_FMT, PROFILER_ZONE_ARG(*root, indent));
    }
    else
    {
        LOG_PUSH_INFO_SCOPE(PROFILER_UZONE_PRINT_FMT, PROFILER_UZONE_ARG(*root, indent));
    }

    ProfilerZone * c = root->child;
    while (c)
    {
        PROFILER_SUMMERY_TREE(c, indent + PROFILER_PRINT_TAB_SIZE);
        c = c->sibling;
    }

}

void profiler_summary(Profiler prof)
{
    LOG_BEGIN_INFO_SCOPE();
    LOG_PUSH_INFO_SCOPE("Profiler Summary:");
    LOG_PUSH_INFO_SCOPE("====================================================");
    
    for (u64 i = 0; i < prof->trees_count; i++)
    {
        PROFILER_SUMMERY_TREE(prof->trees[ i ], 0);
    }
    
    LOG_PUSH_INFO_SCOPE("====================================================");
    LOG_PUSH_INFO_SCOPE("Profiler Summary End");
    LOG_END_INFO_SCOPE();
}

void profiler_zone_begin(Profiler prof, const char *zone, const char *func, const char *file, u32 line) 
{
    if (!prof)
    {
        last_err = PROFILER_ERR_NULL_PROFILER;
        return;
    }

    ASSERT(zone && file, "Zone Or File NULL");

    b8 new_zone = true;
    ProfilerZone** zp = (ProfilerZone**)ht_get_or_add(prof->zones_table, ht_key_cstr(zone), &new_zone);
    ProfilerZone* z;

    if (!new_zone)
    {
        z = *zp;
        z->time_start = plat_time_ticks();
        z->time_end   = 0;
    }
    else
    {
       z = larena_push_struct(prof->arena, ProfilerZone);
       z->child      = NULL;
       z->last_child = NULL;
       z->sibling    = NULL;
       z->parent     = NULL;
       z->name       = zone;
       z->file       = file;
       z->line       = line;
       z->func       = func;
       z->time_start = plat_time_ticks();
       z->time_end   = 0;
    }
    *zp = z;

    if (!prof->trees_count)
    {
        prof->trees[ 0 ]  = z;
        prof->current     = z;
        prof->trees_count = 1;
        return;
    }

    if (prof->current)
    {
        
        if (prof->current->child)
        {
            if (new_zone)
            {
                ProfilerZone* c = prof->current->last_child;
                c->sibling = z;
                prof->current->last_child = z;
                z->parent = prof->current;
            }
        }
        else
        {
            prof->current->child = z;
            prof->current->last_child = z;
            z->parent = prof->current;
        }
    }
    else
    {
        assert(prof->trees_count < PROFILER_MAX_TREES_COUNT);
        
        prof->trees[prof->trees_count++] = z;
    }

    prof->current = z;
}

void profiler_zone_end(Profiler prof)
{
    if (!prof)
    {
        last_err = PROFILER_ERR_NULL_PROFILER;
        return;
    }

    if(!prof->current)
    {
        last_err = PROFILER_ERR_TOO_MANY_END_ZONE;
        return;
    }

    prof->current->time_end = plat_time_ticks();
    u64 total_time = prof->current->time_end - prof->current->time_start;
    prof->current->max_time = MAX(prof->current->max_time, total_time);
    if (prof->current->times_executed)
    {
        prof->current->min_time = MIN(prof->current->min_time, total_time);
    }
    else
    {
        prof->current->min_time = total_time;
    }
    prof->current->total_time += total_time;
    prof->current->times_executed ++;

    prof->current = prof->current->parent;
}
