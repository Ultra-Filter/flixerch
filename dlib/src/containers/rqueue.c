#include <dlib/containers/rqueue.h>

#include <string.h>

#define RQ_DEFAULT_ARENA_RESERVE MB(16)
#define RQ_DEFAULT_ARENA_INIT_COMMIT KB(64)

#define RQ_ERR_RESET() do {last_err = RQ_OK;} while(0)
#define RQ_AT(rq, i) (((u8*)(rq->raw)) + rq->elem_size * (i))
#define RQ_ERR_RET_IF(cond, err, ret_val) \
    do { if ((cond)) { last_err = RING_QUEUE_ERR_ ## err; return ret_val; }} while(0)
#define RQ_ERR_RETv_IF(cond, err) \
    do { if ((cond)) { last_err = RING_QUEUE_ERR_ ## err; return; }} while(0)

static _Thread_local RingQueueErr last_err = RQ_OK;

RingQueue rq_create(u32 initial_cap, u32 sizeof_elem, LinearArena arena)
{
    RQ_ERR_RESET();
    RQ_ERR_RET_IF(!sizeof_elem, CREATE_ZERO_ELEM_SIZE, NULL);
    RQ_ERR_RET_IF(initial_cap > UINT32_MAX / sizeof_elem - sizeof(RingQueueImpl), CREATE_CAPACITY_OVERFLOW, NULL);

    LinearArena a = NULL; 
    b8 owned_arena = arena == NULL; 
    a = owned_arena ? larena_create(RQ_DEFAULT_ARENA_RESERVE, RQ_DEFAULT_ARENA_INIT_COMMIT) : arena;
    RQ_ERR_RET_IF(!a, ARENA_INTERNAL_ERROR, NULL);

    RingQueue rq = larena_push_zero(a, sizeof(RingQueueImpl) + initial_cap * sizeof_elem, _Alignof(RingQueueImpl));
    RQ_ERR_RET_IF(!rq, ARENA_INTERNAL_ERROR, NULL);

    rq->arena       = a;
    rq->arena_owned = owned_arena;
    rq->capacity    = initial_cap;
    rq->length      = 0;
    rq->elem_size   = sizeof_elem;
    rq->h           = 0;
    rq->t           = 0;

    return rq;
}

void rq_destroy(RingQueue *rq)
{
    RQ_ERR_RESET();
    RQ_ERR_RETv_IF(!rq, NULL_QUEUE_PTR);

    if (*rq) {
        if ((*rq)->arena_owned)
        {
            LinearArena * a = &(*rq)->arena; 
            larena_destroy(a);
        }
    }
    else last_err = RING_QUEUE_ERR_NULL_QUEUE;

    *rq = NULL;
}

void rq_reset(RingQueue rq)
{
    RQ_ERR_RESET();
    RQ_ERR_RETv_IF(!rq, NULL_QUEUE);

    rq->length = 0;
    rq->h      = 0;
    rq->t      = 0;
}

b8 rq_push(RingQueue *rq_ptr, const void *elem)
{
    RQ_ERR_RESET();
    RQ_ERR_RET_IF(!rq_ptr, NULL_QUEUE_PTR, false);
    RQ_ERR_RET_IF(!(*rq_ptr), NULL_QUEUE, false);
    RQ_ERR_RET_IF(!elem, NULL_ELEM, false);

    RingQueue rq = *rq_ptr;

    if (rq->length >= rq->capacity)
    {
        RQ_ERR_RET_IF(rq->capacity >= UINT32_MAX / 2, REALLOC_OVERFLOW, false);

        u32 new_cap = MAX(rq->capacity * 2, 32);

        RQ_ERR_RET_IF(new_cap >= UINT32_MAX / rq->elem_size, REALLOC_OVERFLOW, false);

        void * b = larena_resize(
            rq->arena, 
            rq, 
            sizeof(RingQueueImpl) + rq->capacity * rq->elem_size,
            sizeof(RingQueueImpl) + new_cap * rq->elem_size,
            _Alignof(RingQueueImpl)
        );

        RQ_ERR_RET_IF(!b, ARENA_INTERNAL_ERROR, false);

        *rq_ptr = (RingQueue)b;
        rq = *rq_ptr;

        rq->capacity = new_cap;

        if (rq->h != 0)
        {
            memcpy(rq->raw + rq->capacity * rq->elem_size, rq->raw, rq->t * rq->elem_size);
        }

        rq->t = rq->h + rq->length;
    }

    u8* insert_pos = RQ_AT(rq, rq->t);
    memcpy(insert_pos, elem, rq->elem_size);

    rq->t = (rq->t + 1) % rq->capacity;
    rq->length++;

    return true;
}

b8 rq_pop(RingQueue* rq_ptr, void* out)
{
    RQ_ERR_RESET();
    RQ_ERR_RET_IF(!rq_ptr, NULL_QUEUE_PTR, false);
    RQ_ERR_RET_IF(!(*rq_ptr), NULL_QUEUE, false);

    RingQueue rq = *rq_ptr;
    RQ_ERR_RET_IF(rq->length == 0, EMPTY_POP, false);

    // TODO: Shrink if needed.

    u8* pop_pos = RQ_AT(rq, rq->h);
    if (out) memcpy(out, pop_pos, rq->elem_size);
    else { /* No Error In This Case Pop Can Be Used As Delete With NULL Out Arguemnt. */ }

    rq->h = (rq->h + 1) % rq->capacity;
    rq->length--;

    return true;
}

b8 rq_peek(RingQueue rq, void* out)
{
    RQ_ERR_RESET();
    RQ_ERR_RET_IF(!rq, NULL_QUEUE, false);
    RQ_ERR_RET_IF(rq->length == 0, EMPTY_PEEK, false);
    RQ_ERR_RET_IF(!out, PEEK_NULL_OUT, false);

    u8* peek_pos = RQ_AT(rq, rq->h);
    memcpy(out, peek_pos, rq->elem_size);

    return true;
}

const char* rq_err_str(RingQueueErr err)
{
    static const char* RQ_ERR_STRINGS[RING_QUEUE_ERR_COUNT] = {
        [RING_QUEUE_NO_ERROR]                      = "No error",
        [RING_QUEUE_ERR_CREATE_ZERO_ELEM_SIZE]     = "Cannot create RingQueue with zero element size",
        [RING_QUEUE_ERR_CREATE_CAPACITY_OVERFLOW]  = "RingQueue initial capacity causes integer overflow",
        [RING_QUEUE_ERR_CREATE_NULL_OUT]           = "RingQueue creation requires a valid output pointer",
        [RING_QUEUE_ERR_CREATE_ARENA_FAILED]       = "Failed to create LinearArena",
        [RING_QUEUE_ERR_CREATE_ARENA_ALLOC_FAILED] = "Failed to allocate RingQueue memory from LinearArena",
        [RING_QUEUE_ERR_NULL_QUEUE_PTR]            = "RingQueue* argument is NULL",
        [RING_QUEUE_ERR_NULL_QUEUE]                = "RingQueue argument is NULL",
        [RING_QUEUE_ERR_NULL_OUT]                  = "Output pointer is NULL",
        [RING_QUEUE_ERR_NULL_ELEM]                 = "Element pointer is NULL",
        [RING_QUEUE_ERR_ARENA_INTERNAL_ERROR]      = "Linear arena internal error",
        [RING_QUEUE_ERR_REALLOC_OVERFLOW]          = "RingQueue reallocation causes integer overflow",
        [RING_QUEUE_ERR_REALLOC_FAILED]            = "RingQueue reallocation failed",
        [RING_QUEUE_ERR_EMPTY_POP]                 = "Cannot pop from an empty RingQueue",
        [RING_QUEUE_ERR_EMPTY_PEEK]                = "Cannot peek from an empty RingQueue",
        [RING_QUEUE_ERR_PEEK_NULL_OUT]             = "Cannot peek without a valid output pointer",
        [RING_QUEUE_ERR_NULL_ITER]                 = "RingQueue iterator is NULL",
        [RING_QUEUE_ERR_ITER_NULL_QUEUE]           = "RingQueue iterator references a NULL queue"
    };

    if (err < RING_QUEUE_ERR_COUNT && err >= 0)
        return RQ_ERR_STRINGS[ err ];
    return "RING_QUEUE_ERR_UNKOWN";
}

RingQueueErr rq_error(void)
{
    return last_err;
}

RingQueueIter rq_iter_create(RingQueue* rq)
{
    RQ_ERR_RESET();
    RingQueueIter it = { 0 };

    if (!rq || !*rq)
    {
        if (!rq) last_err = RING_QUEUE_ERR_NULL_QUEUE_PTR;
        if (!(*rq)) last_err = RING_QUEUE_ERR_NULL_QUEUE;
    }

    it.rq = rq;
    it.p  = NULL;
    it.i  = 0;

    return it;
}

b8 rq_iter_next(RingQueueIter* rqi)
{
    RQ_ERR_RESET();
    if (!rqi || !rqi->rq)
    {

        if (!rqi) last_err = RING_QUEUE_ERR_NULL_ITER;
        if (!(rqi->rq)) last_err = RING_QUEUE_ERR_ITER_NULL_QUEUE;
    }

    RingQueue rq = *(rqi->rq);

    if (!(rqi->p))
    {
        rqi->p = rq->raw;
        return rq->length != 0;
    }

    rqi->i++;
    rqi->p = RQ_AT(rq, rqi->i);

    if (rqi->i >= rq->length) return false;
    return true;
}

