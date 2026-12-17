#pragma once

#include <dlib/memory/larena.h>
#include <dlib/def.h>

typedef enum RingQueueErr {
    RING_QUEUE_NO_ERROR = 0,
    RING_QUEUE_ERR_CREATE_ZERO_ELEM_SIZE,
    RING_QUEUE_ERR_CREATE_CAPACITY_OVERFLOW,
    RING_QUEUE_ERR_CREATE_NULL_OUT,
    RING_QUEUE_ERR_CREATE_ARENA_FAILED,
    RING_QUEUE_ERR_CREATE_ARENA_ALLOC_FAILED,
    RING_QUEUE_ERR_NULL_QUEUE,
    RING_QUEUE_ERR_NULL_QUEUE_PTR,
    RING_QUEUE_ERR_NULL_OUT,
    RING_QUEUE_ERR_NULL_ELEM,
    RING_QUEUE_ERR_ARENA_INTERNAL_ERROR,
    RING_QUEUE_ERR_REALLOC_OVERFLOW,
    RING_QUEUE_ERR_REALLOC_FAILED,
    RING_QUEUE_ERR_EMPTY_POP,
    RING_QUEUE_ERR_EMPTY_PEEK,
    RING_QUEUE_ERR_PEEK_NULL_OUT,
    RING_QUEUE_ERR_NULL_ITER,
    RING_QUEUE_ERR_ITER_NULL_QUEUE,
    RING_QUEUE_ERR_COUNT
} RingQueueErr;

#define RQ_OK RING_QUEUE_NO_ERROR

typedef struct RingQueueImpl {
    LinearArena arena;
    b8 arena_owned;
    u32 capacity, length, elem_size, h, t;
    u8 raw [];
} RingQueueImpl, *RingQueue;

typedef struct RingQueueIter {
    RingQueue* rq;
    u8* p;
    u32 i;
    b8 brk;
} RingQueueIter;

RingQueue     rq_create(u32 initial_cap, u32 sizeof_elem, LinearArena arena);
void          rq_destroy(RingQueue* rq);
void          rq_reset(RingQueue rq);
b8            rq_push(RingQueue* rq, const void* elem_ref);
b8            rq_pop(RingQueue* rq, void* out);
b8            rq_peek(RingQueue rq, void* out);
RingQueueIter rq_iter_create(RingQueue* rq);
b8            rq_iter_next(RingQueueIter* rqi);

#define rqlen(rq) ((rq) ? (rq)->length : 0)
#define rq_is_empty(rq) ((!(rq)) || !((rq)->length))
#define rq_iter_item(it, T) (T*)(it.p)

#define rq_foreach(T, var, rq) \
    for ( \
        RingQueueIter _it_ = rq_iter_create(&rq); \
        rq_iter_next(&_it_) && !_it_.brk; \
    ) \
        for ( \
            T* _var_ = (_it_.brk = true, (T*)_it_.p), var = *((T*)_it_.p); \
            _var_; \
            *_var_ = var, _it_.brk = 0, _var_ = NULL\
        )

const char*   rq_err_str(RingQueueErr err);
RingQueueErr  rq_error(void);

#define RQ_SUCCESS (rq_error() == RQ_OK)
#define RQ_LAST_ERR_STR  (rq_err_str(rq_error()))
