#include <dlib/memory/carena.h>
#include <dlib/def.h>
#include <string.h>

#define CARENA_INIT_COMMIT_SIZE KB(64)

static _Thread_local ChunkArenaErr last_err = CARENA_OK;

#define CARENA_ERR_RET_IF(cond, err, ret_val) \
    do { if (cond) { last_err = CARENA_ERR_ ## err; /*UNREACHABLE();*/ return ret_val; } } while(0)

#define CARENA_ERR_RETv_IF(cond, err) \
    do { if (cond) { last_err = CARENA_ERR_ ## err; /*UNREACHABLE();*/ return; } } while(0)

#define CARENA_RESET_ERR last_err = CARENA_OK

static inline u64 CA_HASH_NODE(ChunkArenaNode* n)
{
    // Thomas Wang’s hash function - Well Known For Hashing Pointers..
    u64 v = (u64)n;
        v = ~v + (v << 15);
        v =  v ^ (v >> 12);
        v =  v + (v << 2);
        v =  v ^ (v >> 4);
        v =  v * (2057);
        v =  v ^ (v >> 16);
    return v;
}

// Arena cannot fail to create if it fails then FATAL crush (larena too)
ChunkArena carena_create(u64 chunk_size,  u32 align, u64 reserve)
{
    CARENA_RESET_ERR;
    chunk_size = MAX(chunk_size, sizeof(ChunkArenaNode)); // at least align & divisible by align
    chunk_size = MAX(align * (((chunk_size + align) - 1) / align), align); // at least align & divisible by align


    LinearArena la = larena_create(reserve, CARENA_INIT_COMMIT_SIZE);
    ChunkArena ca  = larena_push_struct(la, ChunkArenaImpl);

    ca->larena           = la;
    ca->rewind_mark      = la->used;
    ca->chunk_size       = chunk_size;
    ca->align            = align;
    ca->nodes            = NULL;

    return ca;
}

void carena_destroy(ChunkArena *ca)
{
    CARENA_RESET_ERR;
    CARENA_ERR_RETv_IF(!ca || !(*ca), NULL_CARENA);

    LinearArena a = (*ca)->larena;
    larena_destroy(&a);

    *ca = NULL;
}

void carena_reset(ChunkArena ca)
{
    CARENA_RESET_ERR;
    CARENA_ERR_RETv_IF(!ca, NULL_CARENA);

    ca->nodes = NULL;
    larena_rewind(ca->larena, ca->rewind_mark);
}

void * carena_alloc_chunk(ChunkArena ca)
{
    CARENA_RESET_ERR;
    CARENA_ERR_RET_IF(!ca, NULL_CARENA, NULL);

    if (ca->nodes)
    {
        void* b = (void*)ca->nodes;
        ca->nodes = ca->nodes->next;
        memset(b, 0, ca->chunk_size);
        return b;
    }

    void* b = larena_push_zero(ca->larena, ca->chunk_size, ca->align);
    return b;
}

void carena_free_chunk(ChunkArena ca, void *chunk)
{
    CARENA_RESET_ERR;
    CARENA_ERR_RETv_IF(!ca, NULL_CARENA);
    CARENA_ERR_RETv_IF(!chunk, NULL_ARG);

    const u64 cp   = (u64)chunk;
    const u64 base = align_up(((u64)(ca->larena) + ca->rewind_mark), ca->align);
    const u64 end  = (((u64)ca->larena) + ca->larena->used);

    CARENA_ERR_RETv_IF(cp + ca->chunk_size > end || cp < base , NOT_FROM_CARENA);
    CARENA_ERR_RETv_IF(((cp - base) % ca->chunk_size) != 0, MISS_ALIGNED);

    ChunkArenaNode* n = (ChunkArenaNode*)chunk;
    u64 h = CA_HASH_NODE(n);
    // High probability that this is a duplicate free
    CARENA_ERR_RETv_IF(n->h == h, DUPLICATE_FREE);
    n->next   = ca->nodes;
    n->h      = h;

    ca->nodes = n;
}

void carena_reset_shrink(ChunkArena ca)
{
    CARENA_RESET_ERR;
    CARENA_ERR_RETv_IF(!ca, NULL_CARENA);
    TODO();
}

ChunkArenaErr carena_error(void)
{
    return last_err;
}

const char *carena_error_str(ChunkArenaErr err)
{
    static const char* err_strings [ CARENA_ERR_COUNT ] = {
        [CARENA_ERR_NO_ERROR]             = "No Error",
        [CARENA_ERR_CREATE_LARENA_FAILED] = "Linear Aena Creation Failed",
        [CARENA_ERR_NULL_CARENA]          = "NULL Chunk Arena Arg",
        [CARENA_ERR_LARENA_FAILURE]       = "Linear Arena Failure",
        [CARENA_ERR_NOT_FROM_CARENA]      = "Pointer To Free Not From This Arena",
        [CARENA_ERR_MISS_ALIGNED]         = "Pointer To Free Invalid (Not Aligned Correctly To Be A Chuck)",
        [CARENA_ERR_NULL_ARG]             = "NULL Argument",
        [CARENA_ERR_DUPLICATE_FREE]       = "Pointer To Free Already Free Once"
    };

    if (err >= 0 && err < CARENA_ERR_COUNT) return err_strings[ err ];
    return "Unknown Error";
}

