#pragma once

#include <dlib/def.h>
#include <dlib/memory/carena.h>
#include <dlib/utils/str.h>

#define HT_DEFAULT_MAX_KEY_SIZE 64
#define HT_RESERVE_SIZE GB(1)

typedef struct HashTableKey {
    u32 key_size;
    const void* key;
} HashTableKey;

typedef enum HashTableErr {
    HT_ERR_NO_ERROR,
    HT_ERR_NULL_HASH_TABLE,
    HT_ERR_EMPTY_KEY,
    HT_ERR_NULL_VALUE,
    HT_ERR_KEY_ALREADY_EXISTS,
    HT_ERR_KEY_DOES_NOT_EXIST,
    HT_ERR_OVERFLOW,
    HT_ERR_CREATE_WITH_NO_BUCKETS,
    HT_ERR_CREATE_WITH_ZERO_VALUE_SIZE,
    HT_ERR_CREATE_WITH_ZERO_MAX_KEY_SIZE,
    HT_ERR_NULL_ITERATOR,
    HT_ERR_COUNT
} HashTableErr;

#define HT_OK HT_ERR_NO_ERROR

typedef struct HashTableBucket {
    struct HashTableBucket* next;
    u64 hash;
    u32 key_size;
    ALIGN16 u8 kv[]; // value lives in kv + max_key_size
} HashTableBucket;
/*
    Hash Table:
    - Pointers lives until destroy\clear.
    - Hash table ownes all memory related to it and values and keys are copied from user data.
    - Access via user-owned temp key can be done using ht_key* funcs or creating HashTableKey yourself.
    - Its undefined behaviour to use HashTableIter while changing the hash table structure like remove/add so avoid it.
*/
typedef struct HashTableImpl {
    ChunkArena nodes_arena;
    LinearArena bucket_arena;
    HashTableBucket** buckets;
    u64 buckets_count;
    u64 nodes_count;
    u32 value_size;
    u32 max_key_size;
} HashTableImpl, *HashTable;

typedef struct HashTableIter {
    HashTable ht;
    const HashTableBucket* current;
    u64 bucket_index;
    b8 brk; // break flag used by iter
} HashTableIter;

HashTable   ht_create(u64 init_buckets_count, u32 val_size, u32 max_key_size); // max key size aligned up to multiple of 16
void        ht_destroy(HashTable* ht);
b8          ht_add(HashTable ht, HashTableKey key, const void* value); // failed if exists
b8          ht_add_or_set(HashTable ht, HashTableKey key, const void* value);
b8          ht_remove(HashTable ht, HashTableKey key); // failed if not exists
void*       ht_get(HashTable ht, HashTableKey key); // failed if not exists
void*       ht_get_or_add(HashTable ht, HashTableKey key, b8* is_new); // is_new = true <=> key does not_existed
const void* ht_read(HashTable ht, HashTableKey key); // failed if not exists & returns readonly value
b8          ht_set(HashTable ht, HashTableKey key, const void* value); // failed if not exists
b8          ht_exist(HashTable ht, HashTableKey key);
void        ht_clear(HashTable ht);

HashTableKey ht_key_str(String s);
HashTableKey ht_key_cstr(const char* cstr);
HashTableKey ht_key(const void* key, u32 key_size);

#define ht_len(ht) ((ht)->entries_count)
#define ht_is_empty(ht) ((ht)->entries_count == 0)
#define ht_get_typed(ht, key, T) (T*)ht_get(ht, key)
#define ht_read_typed(ht, key, T) (const T*)ht_read(ht, key)

HashTableIter ht_iter_create(HashTable ht);
b8            ht_iter_next(HashTableIter * ht_it);

#define ht_iter_key(it) (const void*)((it).current->kv)
#define ht_iter_item(it) (void*)(((it).current->kv) + (it).ht->max_key_size)
#define ht_iter_key_typed(it, T) (const T*)((it).current->kv)
#define ht_iter_item_typed(it, T) (T*)(((it).current->kv) + (it).ht->max_key_size)
#define ht_iter_key_size(it) ((it).current->key_size)

// read only foreach.
// DO NOT change the ht while looping No add/remove.
// var is a shallow copy so write to var is ignored.
// use ht_iter_item to get a mutable pointer to current value.
// Loop is unorderesd (but determenistic)
#define ht_foreach(T, var, ht) \
    for ( \
        HashTableIter _it_ = ht_iter_create(ht); \
        ht_iter_next(&_it_) && !_it_.brk; \
    ) \
        for ( \
            const T* _var_ = (_it_.brk = true, ht_iter_item_typed(_it_, T)), var = *(ht_iter_item_typed(_it_, T)); \
            _var_; \
            _it_.brk = 0, _var_ = NULL\
        )

HashTableErr ht_error(void);
const char*  ht_err_str(HashTableErr err);

#define HT_SUCCESS (ht_error() == HT_OK)
#define HT_LAST_ERR_STR (ht_err_str(ht_error()))
