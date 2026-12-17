#include <dlib/containers/htable.h>
#include <dlib/utils/logger.h>
#include <string.h>

#define HT_LA_RESERVE_CAPACITY MB(1)
#define HT_CA_RESERVE_CAPACITY MB(512)
#define HT_LA_MIN_INITIAL_COMMIT KB(64)
#define HASH_TABLE_MAX_LOAD_FACTOR 2.0F

#define HT_ERR_RET_IF(cond, err, ret) \
    do { if (cond) { last_err = HT_ERR_ ## err; return ret; } } while(0)
#define HT_ERR_RETv_IF(cond, err) \
    do { if (cond) { last_err = HT_ERR_ ## err; return; } } while(0)

static _Thread_local HashTableErr last_err = HT_OK;

#define BUCKET_TO_V(ht, b) (((u8*)((b)->kv)) + (ht)->max_key_size)
#define HT_ERR_RESET last_err = HT_OK

static void HT_RESIZE(HashTable ht)
{
    LOG_INFO("HT Resize");
    const u64 old = ht->buckets_count;
    HT_ERR_RETv_IF(old > U64_MAX / 2, OVERFLOW);

    ht->buckets_count = MAX(ht->buckets_count * 2, 8);
    ht->buckets = larena_resize_arr(ht->bucket_arena, ht->buckets, HashTableBucket*, old, ht->buckets_count);

    u64 mark    = ht->bucket_arena->used;

    HashTableBucket** copy = larena_push_arr(ht->bucket_arena, HashTableBucket*, old);
    memcpy(copy, ht->buckets, old * sizeof(HashTableBucket*));
    memset(ht->buckets, 0, ht->buckets_count * sizeof(HashTableBucket*));

    for (u32 i = 0; i < old; i++)
    {
        HashTableBucket* b = copy[ i ];
        while (b)
        {
            HashTableBucket* bn = b->next;

            u64 idx = b->hash % ht->buckets_count;
            b->next = ht->buckets[ idx ];
            ht->buckets[ idx ] = b; 

            b = bn;
        }
    }

    larena_rewind(ht->bucket_arena, mark);
}

static u64 HASH(const void* key, u32 l)
{
    const u64 fnv64_offset = 14695981039346656037ULL;
    const u64 fnv64_prime  = 1099511628211ULL;

    u64 h = fnv64_offset;
    for (const u8 * k = (u8*)key; k < (u8*)key + l; k++)
    {
        h ^= (u64)(*(u8*)k);
        h *= fnv64_prime;
    }

    return h;
}

HashTable ht_create(u64 init_buckets_count, u32 val_size, u32 max_key_size)
{
    HT_ERR_RESET;
    HT_ERR_RET_IF(!init_buckets_count, CREATE_WITH_NO_BUCKETS, NULL);
    HT_ERR_RET_IF(!val_size, CREATE_WITH_ZERO_VALUE_SIZE, NULL);
    HT_ERR_RET_IF(!max_key_size, CREATE_WITH_ZERO_MAX_KEY_SIZE, NULL);

    max_key_size = ((max_key_size + 15) / 16) * 16;
    const u64 bucket_size = val_size + max_key_size + sizeof(HashTableBucket);
    HT_ERR_RET_IF(bucket_size > (U64_MAX - sizeof(HashTableImpl)) / init_buckets_count, OVERFLOW, NULL);
    const u64 comm = MAX(HT_LA_MIN_INITIAL_COMMIT, bucket_size * init_buckets_count + sizeof(HashTableImpl));

    LinearArena la = larena_create(HT_LA_RESERVE_CAPACITY, comm);
    ChunkArena  ca = carena_create(bucket_size, 16, HT_CA_RESERVE_CAPACITY);

    HashTable ht = larena_push_struct(la, HashTableImpl);
    ht->buckets            = larena_push_arr(la, HashTableBucket*, init_buckets_count);
    ht->bucket_arena       = la;
    ht->nodes_arena        = ca;
    ht->buckets_count      = init_buckets_count;
    ht->nodes_count        = 0;
    ht->value_size         = val_size;
    ht->max_key_size       = max_key_size;

    return ht;
}

void ht_destroy(HashTable *ht) 
{
    HT_ERR_RESET;
    HT_ERR_RETv_IF(!ht || !(*ht), NULL_HASH_TABLE);

    HashTable t = *ht;
    carena_destroy(&t->nodes_arena);
    LinearArena la = t->bucket_arena;
    larena_destroy(&la);
    *ht = NULL;
}

b8 ht_add(HashTable ht, HashTableKey key, const void *value) 
{
    HT_ERR_RESET;
    HT_ERR_RET_IF(!ht, NULL_HASH_TABLE, false);
    HT_ERR_RET_IF(!key.key || !key.key_size, EMPTY_KEY, false);
    HT_ERR_RET_IF(!value, NULL_VALUE, false);

    const u64 h = HASH(key.key, key.key_size);
    const u64 idx = h % ht->buckets_count;

    HashTableBucket* bucket = ht->buckets[ idx ];
    HashTableBucket* c = bucket;

    while (c)
    {
        HT_ERR_RET_IF(
            c->hash == h && c->key_size == key.key_size && memcmp(c->kv, key.key, key.key_size) == 0,
            KEY_ALREADY_EXISTS,
            false
        );
        c = c->next;
    }

    HashTableBucket* nb =  carena_alloc_typed(ht->nodes_arena, HashTableBucket);

    nb->next     = bucket;
    nb->hash     = h;
    nb->key_size = key.key_size;
    memcpy(nb->kv, key.key, key.key_size);

    memcpy(BUCKET_TO_V(ht, nb), value, ht->value_size);

    ht->buckets[ idx ] = nb;
    ht->nodes_count++;

    const f32 load_factor = (f32)ht->nodes_count / (f32)ht->buckets_count;
    if (load_factor > HASH_TABLE_MAX_LOAD_FACTOR)
    {
        HT_RESIZE(ht);
    }

   return true;
}


b8 ht_add_or_set(HashTable ht, HashTableKey key, const void *value)
{
    HT_ERR_RESET;
    HT_ERR_RET_IF(!ht, NULL_HASH_TABLE, false);
    HT_ERR_RET_IF(!key.key || !key.key_size, EMPTY_KEY, false);
    HT_ERR_RET_IF(!value, NULL_VALUE, false);

    const u64 h = HASH(key.key, key.key_size);
    const u64 idx = h % ht->buckets_count;

    HashTableBucket* bucket = ht->buckets[ idx ];
    HashTableBucket* c = bucket;

    while (c)
    {
        if (c->hash == h && c->key_size == key.key_size && memcmp(c->kv, key.key, key.key_size) == 0)
        {
            memcpy(BUCKET_TO_V(ht, c), value, ht->value_size);
            return true;
        }
        c = c->next;
    }

    HashTableBucket* nb =  carena_alloc_typed(ht->nodes_arena, HashTableBucket);

    nb->next     = bucket;
    nb->hash     = h;
    nb->key_size = key.key_size;
    memcpy(nb->kv, key.key, key.key_size);
    memcpy(BUCKET_TO_V(ht, nb), value, ht->value_size);

    ht->buckets[ idx ] = nb;
    ht->nodes_count++;

    const f32 load_factor = (f32)ht->nodes_count / (f32)ht->buckets_count;
    if (load_factor > HASH_TABLE_MAX_LOAD_FACTOR)
    {
        HT_RESIZE(ht);
    }

    return true;
}

b8 ht_remove(HashTable ht, HashTableKey key)
{
    HT_ERR_RESET;
    HT_ERR_RET_IF(!ht, NULL_HASH_TABLE, false);
    HT_ERR_RET_IF(!key.key || !key.key_size, EMPTY_KEY, false);

    const u64 h = HASH(key.key, key.key_size);
    const u64 idx = h % ht->buckets_count;

    HashTableBucket* c  = ht->buckets[ idx ];
    HashTableBucket* cp = NULL;

    while (c)
    {
        if (c->hash == h && c->key_size == key.key_size && memcmp(c->kv, key.key, key.key_size) == 0)
        {
            if (cp)
            {
                cp->next = c->next;
            }
            else
            {
                ht->buckets[ idx ] = c->next;
            }

            carena_free(ht->nodes_arena, c);
            ht->nodes_count--;
            return true;
        }

        cp = c;
        c = c->next;
    }

    last_err = HT_ERR_KEY_DOES_NOT_EXIST;
    return false;
}

void * ht_get(HashTable ht, HashTableKey key)
{
    HT_ERR_RESET;
    HT_ERR_RET_IF(!ht, NULL_HASH_TABLE, false);
    HT_ERR_RET_IF(!key.key || !key.key_size, EMPTY_KEY, false);

    const u64 h = HASH(key.key, key.key_size);
    const u64 idx = h % ht->buckets_count;

    HashTableBucket* c  = ht->buckets[ idx ];

    while (c)
    {
        if (c->hash == h && c->key_size == key.key_size && memcmp(c->kv, key.key, key.key_size) == 0)
        {
            return BUCKET_TO_V(ht, c);
        }

        c = c->next;
    }

    last_err = HT_ERR_KEY_DOES_NOT_EXIST;
    return NULL;
}

void * ht_get_or_add(HashTable ht, HashTableKey key, b8* is_new)
{
    HT_ERR_RESET;
    HT_ERR_RET_IF(!ht, NULL_HASH_TABLE, false);
    HT_ERR_RET_IF(!key.key || !key.key_size, EMPTY_KEY, false);

    const u64 h = HASH(key.key, key.key_size);
    const u64 idx = h % ht->buckets_count;

    HashTableBucket* c  = ht->buckets[ idx ];

    while (c)
    {
        if (c->hash == h && c->key_size == key.key_size && memcmp(c->kv, key.key, key.key_size) == 0)
        {
            if (*is_new) *is_new = false;
            return BUCKET_TO_V(ht, c);
        }

        c = c->next;
    }

    if (*is_new) *is_new = true;
    c = ht->buckets[ idx ];

    HashTableBucket* nb =  carena_alloc_typed(ht->nodes_arena, HashTableBucket);

    nb->next     = c;
    nb->hash     = h;
    nb->key_size = key.key_size;
    memcpy(nb->kv, key.key, key.key_size);

    ht->buckets[ idx ] = nb;
    ht->nodes_count++;

    const f32 load_factor = (f32)ht->nodes_count / (f32)ht->buckets_count;
    if (load_factor > HASH_TABLE_MAX_LOAD_FACTOR)
    {
        HT_RESIZE(ht);
    }

    return BUCKET_TO_V(ht, nb);
}

const void * ht_read(HashTable ht, HashTableKey key) 
{
    return ht_get(ht, key);
}

b8 ht_set(HashTable ht, HashTableKey key, const void *value) 
{
    HT_ERR_RESET;
    HT_ERR_RET_IF(!ht, NULL_HASH_TABLE, false);
    HT_ERR_RET_IF(!key.key || !key.key_size, EMPTY_KEY, false);
    HT_ERR_RET_IF(!value, NULL_VALUE, false);

    const u64 h = HASH(key.key, key.key_size);
    const u64 idx = h % ht->buckets_count;

    HashTableBucket* c  = ht->buckets[ idx ];

    while (c)
    {
        if (c->hash == h && c->key_size == key.key_size && memcmp(c->kv, key.key, key.key_size) == 0)
        {
            memcpy(BUCKET_TO_V(ht, c), value, ht->value_size);
            return true;
        }

        c = c->next;
    }

    last_err = HT_ERR_KEY_DOES_NOT_EXIST;
    return false; 
}

b8 ht_exist(HashTable ht, HashTableKey key)
{
    HT_ERR_RESET;
    HT_ERR_RET_IF(!ht, NULL_HASH_TABLE, false);
    HT_ERR_RET_IF(!key.key || !key.key_size, EMPTY_KEY, false);

    const u64 h = HASH(key.key, key.key_size);
    const u64 idx = h % ht->buckets_count;

    HashTableBucket* c  = ht->buckets[ idx ];

    while (c)
    {
        if (c->hash == h && c->key_size == key.key_size && memcmp(c->kv, key.key, key.key_size) == 0)
        {
            return true;
        }

        c = c->next;
    }

    return false;
}

void ht_clear(HashTable ht)
{ 
    HT_ERR_RESET;
    HT_ERR_RETv_IF(!ht, NULL_HASH_TABLE);

    for (u64 i = 0; i < ht->buckets_count; i++)
    {
        HashTableBucket* c  = ht->buckets[ i ];
        while (c)
        {
            HashTableBucket* to_free = c;
            c = c->next;
            carena_free(ht->nodes_arena, to_free);
        }

        ht->buckets[ i ] = NULL;
    }

    ht->buckets_count = 0;
}

HashTableKey ht_key_str(String s) {
  HashTableKey k = {.key = s.bytes, .key_size = s.len};
  return k;
}

HashTableKey ht_key_cstr(const char *cstr) 
{
    HashTableKey k = { .key = cstr, .key_size = strlen(cstr) }; 
    return k;
}

HashTableKey ht_key(const void *key, u32 key_size) 
{
    HashTableKey k = { .key = key, .key_size = key_size };
    return k; 
}

HashTableIter ht_iter_create(HashTable ht)
{
    HashTableIter it = { .brk = true };
    HT_ERR_RESET;
    HT_ERR_RET_IF(!ht, NULL_HASH_TABLE, it);

    it.brk          = false;
    it.bucket_index = 0;
    it.current      = NULL;
    it.ht           = ht;

    return it;
}

b8 ht_iter_next(HashTableIter *ht_it) 
{
    HT_ERR_RESET;
    HT_ERR_RET_IF(!ht_it, NULL_ITERATOR, false);
    HT_ERR_RET_IF(!ht_it->ht, NULL_HASH_TABLE, false);

    if (ht_it->current && ht_it->current->next)
    {
        ht_it->current = ht_it->current->next;
        return true;
    }
    else if (ht_it->bucket_index < ht_it->ht->buckets_count)
    {
        for (u64 i = ht_it->bucket_index + 1; i < ht_it->ht->buckets_count; i++)
        {
            if (ht_it->ht->buckets[ i ])
            {
                ht_it->bucket_index = i;
                ht_it->current      = ht_it->ht->buckets[ i ];
                return true;
            }
        }
    }

    return false;
}

HashTableErr ht_error(void)  { return last_err;  }

const char *ht_err_str(HashTableErr err)
{
    static const char* err_strings [ HT_ERR_COUNT ] =
    {
        [ HT_ERR_NO_ERROR ]                      = "No Error",
        [ HT_ERR_NULL_HASH_TABLE ]               = "NULL Hash Table Argument",
        [ HT_ERR_EMPTY_KEY ]                     = "Empty Key Is Invalid",
        [ HT_ERR_NULL_VALUE ]                    = "NULL Value Argument",
        [ HT_ERR_KEY_ALREADY_EXISTS ]            = "Key Already Exists",
        [ HT_ERR_KEY_DOES_NOT_EXIST ]            = "Key Does Not Exists",
        [ HT_ERR_OVERFLOW ]                      = "Overflow",
        [ HT_ERR_CREATE_WITH_NO_BUCKETS ]        = "Creation Of Hash Table With No Buckets",
        [ HT_ERR_CREATE_WITH_ZERO_VALUE_SIZE ]   = "Creation Of Hash Table With Zero Value Size",
        [ HT_ERR_CREATE_WITH_ZERO_MAX_KEY_SIZE ] = "Creation Of Hash Table With Zero Max Key Size",
        [ HT_ERR_NULL_ITERATOR ]                 = "Iterator Is NULL"
    };

    if (err >= 0 && err < HT_ERR_COUNT) return err_strings[ err ];
    return "Unknown Error";
}


