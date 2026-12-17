#pragma once

#include <dlib/def.h>
#include <dlib/memory/larena.h>

#define DARRAY_DEFAULT_RESERVE MB(128)
#define DARRAY_DEFAULT_INIT_COMMIT KB(64)

typedef enum DynamicArrayErr {
    DARRAY_ERR_NO_ERROR,
    DARRAY_ERR_ZERO_RESERVE,
    DARRAY_ERR_ZERO_ITEM_SIZE,
    DARRAY_ERR_NULL_ARENA,
    DARRAY_ERR_NULL_DARRAY,
    DARRAY_ERR_NULL_ARG,
    DARRAY_ERR_EMPTY_DARRAY,
    DARRAY_ERR_OUT_OF_BOUNDS,
    DARRAY_ERR_OUT_OF_RESERVE,
    DARRAY_ERR_COUNT
} DynamicArrayErr;

#define DARRAY_OK DARRAY_ERR_NO_ERROR

typedef struct DynamicArrayImpl {
    LinearArena arena;
    u64 len, cap, reserve;
    u32 item_size, item_align;
    u8* items;
} DynamicArrayImpl, *DynamicArray;

typedef i32 (*DynamicArrayComparator)(const void*, const void*);

DynamicArray darray_create(u64 reserve_size, u64 initial_capacity, u32 item_size, u32 item_align);
void         darray_destroy(DynamicArray* darray);
b8           darray_push(DynamicArray darray, void* item);
b8           darray_pop(DynamicArray darray, void* out);
b8           darray_remove_at(DynamicArray darray, u64 index);
b8           darray_remove_at_unordered(DynamicArray darray, u64 index);
b8           darray_insert_at(DynamicArray darray, void* item, u32 index);
void         darray_clear(DynamicArray darray);
void         darray_sort(DynamicArray darray, DynamicArrayComparator comparator);
void*        darray_at(DynamicArray darray, u32 index);

#define darray_make(init_cap, T) darray_create(DARRAY_DEFAULT_RESERVE, init_cap, sizeof(T), _Alignof(T));
#define darray_make_T(reserve, init_cap, T) darray_create(reserve, init_cap, sizeof(T), _Alignof(T));
#define darray_at_T(darr, idx) (T*)darray_at(darr, idx)

DynamicArrayErr darray_error(void);
const char*     darray_err_str(DynamicArrayErr err);

#define DARRAY_SUCCESS (darray_error() == DARRAY_OK)
#define DARRAY_ERR_STR darray_err_str(darray_error())

