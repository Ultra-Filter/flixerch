#include "dlib/memory/larena.h"
#include <dlib/containers/darray.h>
#include <string.h>
#include <stdlib.h>

#define DARR_ERR_RET_IF(cond, err, ret) do { \
    if (cond) { last_err = DARRAY_ERR_ ## err; return ret; } } while (0)

#define DARR_ERR_RETv_IF(cond, err) do { \
    if (cond) { last_err = DARRAY_ERR_ ## err; return; } } while (0)

static _Thread_local DynamicArrayErr last_err = DARRAY_OK;

DynamicArray darray_create(u64 reserve_size, u64 initial_capacity, u32 item_size, u32 item_align) {
    last_err = DARRAY_OK;

    DARR_ERR_RET_IF(!reserve_size, ZERO_RESERVE, NULL);
    DARR_ERR_RET_IF(!item_size, ZERO_ITEM_SIZE, NULL);

    u64 commit = MAX(DARRAY_DEFAULT_INIT_COMMIT, initial_capacity * item_size + sizeof(DynamicArrayImpl));
    DARR_ERR_RET_IF(reserve_size < commit, OUT_OF_RESERVE, NULL);

    LinearArena la = larena_create(reserve_size, commit);
    DynamicArray darray = larena_push_struct(la, DynamicArrayImpl);

    darray->arena      = la;
    darray->len        = 0;
    darray->cap        = initial_capacity;
    darray->item_size  = item_size;
    darray->item_align = item_align;
    darray->reserve    = reserve_size;
    darray->items      = initial_capacity ? larena_push(la, item_size * initial_capacity, item_align) : NULL;

    return darray;
}

void darray_destroy(DynamicArray* darray) {
    if (darray && *darray) {
        LinearArena la = (*darray)->arena;
        larena_destroy(&la);
        *darray = NULL;
    }
}

b8 darray_push(DynamicArray darray, void* item) {
    last_err = DARRAY_OK;

    DARR_ERR_RET_IF(!darray, NULL_DARRAY, false);
    DARR_ERR_RET_IF(!item, NULL_ARG, false);

    if (darray->len >= darray->cap) {
        u64 new_capacity = MAX(darray->cap * 2, 32);
        DARR_ERR_RET_IF(new_capacity * darray->item_size >= darray->reserve, OUT_OF_RESERVE, false);

        darray->items = larena_resize(
            darray->arena,
            darray->items,
            darray->item_size * darray->cap,
            darray->item_size * new_capacity,
            darray->item_align
        );
        darray->cap = new_capacity;
    }

    memcpy(
        darray->items + darray->len * darray->item_size,
        item,
        darray->item_size
    );

    darray->len++;
    return true;
}

b8 darray_pop(DynamicArray darray, void* out) {
    last_err = DARRAY_OK;

    DARR_ERR_RET_IF(!darray, NULL_DARRAY, false);
    // DARR_ERR_RET_IF(!out, NULL_ARG, false); - Allow empty pop
    DARR_ERR_RET_IF(!darray->len, EMPTY_DARRAY, false);

    if (out) memcpy(
        out,
        darray->items + (darray->len - 1) * darray->item_size,
        darray->item_size
    );

    // TODO: Shrink on len < 0.25 * capacity ?
    darray->len--;

    return true;
}

b8 darray_remove_at(DynamicArray darray, u64 index) {
    last_err = DARRAY_OK;

    DARR_ERR_RET_IF(!darray, NULL_DARRAY, false);
    DARR_ERR_RET_IF(index >= darray->len, OUT_OF_BOUNDS, false);

    if (index + 1 < darray->len) memmove(
        darray->items + darray->item_size * index,
        darray->items + darray->item_size * (index + 1),
        darray->item_size * (darray->len - index - 1)
    );

    // TODO: Shrink on len < 0.25 * capacity ?
    darray->len--;
    return true;
}

b8 darray_remove_at_unordered(DynamicArray darray, u64 index) {
    last_err = DARRAY_OK;

    DARR_ERR_RET_IF(!darray, NULL_DARRAY, false);
    DARR_ERR_RET_IF(index >= darray->len, OUT_OF_BOUNDS, false);

    if (index + 1 < darray->len) memmove(
            darray->items + darray->item_size * index,
            darray->items + darray->item_size * (darray->len - 1),
            darray->item_size
        );

    // TODO: Shrink on len < 0.25 * capacity ?
    darray->len--;

    return true;
}

b8 darray_insert_at(DynamicArray darray, void* item, u32 index) {
    last_err = DARRAY_OK;

    DARR_ERR_RET_IF(!darray, NULL_DARRAY, false);
    DARR_ERR_RET_IF(!item, NULL_ARG, false);

    index = MIN(index, darray->len);
    if (index == darray->len)
        return darray_push(darray, item);

    if (darray->len >= darray->cap) {
        u64 new_capacity = MAX(darray->cap * 2, 32);
        DARR_ERR_RET_IF(new_capacity * darray->item_size >= darray->reserve, OUT_OF_RESERVE, false);

        darray->items = larena_resize(
            darray->arena,
            darray->items,
            darray->item_size * darray->cap,
            darray->item_size * new_capacity,
            darray->item_align
        );
        darray->cap = new_capacity;
    }

    memmove(
        darray->items + darray->item_size * (index + 1),
        darray->items + darray ->item_size * index,
        darray->item_size * (darray->len - index)
    );

    memcpy(
        darray->items + darray->item_size * index,
        item, darray->item_size
    );

    darray->len++;

    return true;
}

void darray_clear(DynamicArray darray) {
    last_err = DARRAY_OK;

    DARR_ERR_RETv_IF(!darray, NULL_DARRAY);

    // TODO: Shrink on len < 0.25 * capacity ?
    darray->len = 0;
}

void darray_sort(DynamicArray darray, DynamicArrayComparator comparator) {
    last_err = DARRAY_OK;

    DARR_ERR_RETv_IF(!darray, NULL_DARRAY);
    DARR_ERR_RETv_IF(!comparator, NULL_ARG);

    qsort(
        darray->items,
        darray->len,
        darray->item_size,
        comparator
    );
}

void* darray_at(DynamicArray darray, u32 index) {
    last_err = DARRAY_OK;

    DARR_ERR_RET_IF(!darray, NULL_DARRAY, NULL);
    DARR_ERR_RET_IF(index >= darray->len, OUT_OF_BOUNDS , NULL);

    return darray->items + darray->item_size * index;
}

DynamicArrayErr darray_error(void) { return last_err; }

const char* darray_err_str(DynamicArrayErr err) {
    static const char* tostr[ DARRAY_ERR_COUNT ] = {
        [DARRAY_ERR_NO_ERROR]       = "No Error",
        [DARRAY_ERR_ZERO_RESERVE]   = "Zero Reserve Size",
        [DARRAY_ERR_ZERO_ITEM_SIZE] = "Zero Item Size",
        [DARRAY_ERR_NULL_ARENA]     = "NULL Arena",
        [DARRAY_ERR_NULL_DARRAY]    = "NULL Dynamic Array",
        [DARRAY_ERR_NULL_ARG]       = "NULL Argument",
        [DARRAY_ERR_EMPTY_DARRAY]   = "Empty Dynamic Array",
        [DARRAY_ERR_OUT_OF_BOUNDS]  = "Out Of Bounds",
        [DARRAY_ERR_OUT_OF_RESERVE] = "Out Of Reserve Memory"
    };

    if (err >= 0 && err < DARRAY_ERR_COUNT) return tostr[ err ];
    return "Unknown Error";
}

