#pragma once

#include <dlib/def.h>
#include <dlib/memory/larena.h>

#define CHUNK_ARENA_MIN_CHUNK_SIZE (sizeof(ChunkArenaNode))

typedef enum ChunkArenaErr {
    CARENA_ERR_NO_ERROR,
    CARENA_ERR_CREATE_LARENA_FAILED,
    CARENA_ERR_NULL_CARENA,
    CARENA_ERR_LARENA_FAILURE,
    CARENA_ERR_NOT_FROM_CARENA,
    CARENA_ERR_MISS_ALIGNED,
    CARENA_ERR_NULL_ARG,
    CARENA_ERR_DUPLICATE_FREE,
    CARENA_ERR_COUNT
} ChunkArenaErr;

#define CARENA_OK CARENA_ERR_NO_ERROR

typedef struct ChunkArenaNode
{
    struct ChunkArenaNode* next;
    u64 h;
} ChunkArenaNode;

typedef struct ChunkArenaImpl {
    LinearArena larena;
    u64 rewind_mark;
    u64 chunk_size;
    u32 align;
    struct ChunkArenaNode* nodes;
} ChunkArenaImpl, *ChunkArena;

ChunkArena carena_create(u64 chunk_size, u32 align, u64 reserve_capacity); // O(capacity * chunk_size)
void       carena_destroy(ChunkArena* ca); // O(1)
void       carena_reset(ChunkArena ca); // O(capacity)
void*      carena_alloc_chunk(ChunkArena ca); // O(1) amortized
void       carena_free_chunk(ChunkArena ca, void* chunk); // O(1)
void       carena_reset_shrink(ChunkArena ca);

#define carena_free(ca, chunk) do { carena_free_chunk(ca, chunk); chunk = NULL; } while (0)
#define carena_alloc_typed(ca, T) (T*)carena_alloc_chunk(ca)
#define carena_create_typed(T, reserve) carena_create(sizeof(T), _Alignof(T), reserve)

ChunkArenaErr carena_error(void);
const char*   carena_err_str(ChunkArenaErr err);

#define CARENA_SUCCESS (carena_error() == CARENA_OK)
#define CARENA_LAST_ERR_STR carena_err_str(carena_error())
